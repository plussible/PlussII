#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Shards::Given sizes the shards by the weights: here the first device takes three times the rows of the second, and the step still equals the one-device step.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  Net a(cfg, 1ULL);
  Net b = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Net(cfg, 1ULL);
  }();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.shards = par::Shards::Given;
  options.weights = {3.0, 1.0};
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
  };
  Net single(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  single_optimizer.clear();
  pluss::nn::losses::MSE(single->forward(x), y).reverse();
  single_optimizer.step();
  dp.step(x, y, loss);
  double gap = 0.0;
  const auto p = single->parameters();
  const auto q = a->parameters();
  for (std::size_t k = 0; k < p.size(); ++k) gap = std::max(gap, p[k]->detach().sub(q[k]->detach()).abs().max().to(pluss::pCPU).item<double>());
  out.writeln("largest parameter difference below 1e-12", gap < 1e-12);
}

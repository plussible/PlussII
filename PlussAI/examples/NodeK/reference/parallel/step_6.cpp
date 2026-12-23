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
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Tensors of a batch cut together: inputs, a weight per row and targets.
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  std::vector<Net*> models{&a, &b};
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series weight = pluss::series::linspace(0.5, 1.5, 8, cfg).reshape({8, 1});
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  const pluss::Series loss = dp.step({x, weight, y}, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    const pluss::Series error = (*models[static_cast<std::size_t>(r)])->forward(shard[0]).sub(shard[2]);
    return error.square().mul(shard[1]).mean();
  });
  out.writeln("weighted loss", loss.item<double>());
}

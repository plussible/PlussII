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
  // A training loop: a new batch every step, the loss falls.
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::Adam optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  std::vector<Net*> models{&a, &b};
  const pluss::Series x = pluss::series::randn({64, 3}, cfg, 2ULL);
  const pluss::Series y = x.select(1, 0).mul(x.select(1, 1)).reshape({64, 1});
  for (int step = 0; step < 5; ++step) {
    const pluss::Series loss = dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
    out.writeln("step", step, "loss", loss.item<double>());
  }
}

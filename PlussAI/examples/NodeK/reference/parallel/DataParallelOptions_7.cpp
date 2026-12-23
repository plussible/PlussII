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
  // Reduce::Collective needs every replica on a device of its own; replicas on the CPU are an error.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.reduce = par::Reduce::Collective;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({4, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({4, 1}, cfg, 3ULL);
  try {
    dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
    });
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

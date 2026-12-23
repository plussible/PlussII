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
  // The primary is the first replica: the one the optimizer works on.
  Net a(cfg, 1ULL), b(cfg, 2ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  out.writeln("parameters", dp.primary().parameters().size(), "is the first replica", &dp.primary() == a.get());
}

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

// The largest difference between the parameters of two models.
pluss::Series gap(pluss::nn::Module& a, pluss::nn::Module& b) {
  const auto pa = a.parameters();
  const auto pb = b.parameters();
  pluss::Series worst = pluss::series::zeros({}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  for (std::size_t k = 0; k < pa.size(); ++k) worst = worst.maximum(pa[k]->detach().sub(pb[k]->detach()).abs().max());
  return worst;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // workers = 1 runs the replicas one after the other: the result is the same, bit for bit.
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  Net first_a(cfg, 1ULL), first_b(cfg, 1ULL), second_a(cfg, 1ULL), second_b(cfg, 1ULL);
  pluss::nn::optim::Adam first_optimizer(first_a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  pluss::nn::optim::Adam second_optimizer(second_a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallelOptions serial;
  serial.workers = 1;
  par::DataParallel first({first_a.get(), first_b.get()}, first_optimizer);
  par::DataParallel second({second_a.get(), second_b.get()}, second_optimizer, serial);
  std::vector<Net*> first_models{&first_a, &first_b};
  std::vector<Net*> second_models{&second_a, &second_b};
  for (int step = 0; step < 3; ++step) {
    (void)first.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& s) {
      return pluss::nn::losses::MSE((*first_models[static_cast<std::size_t>(r)])->forward(s[0]), s[1]);
    });
    (void)second.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& s) {
      return pluss::nn::losses::MSE((*second_models[static_cast<std::size_t>(r)])->forward(s[0]), s[1]);
    });
  }
  out.writeln("largest difference between all threads and one", gap(*first_a.get(), *second_a.get()).item<double>());
}

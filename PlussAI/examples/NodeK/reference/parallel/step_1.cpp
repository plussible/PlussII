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
  // Four replicas and one device take the same step on the same batch: same loss, same parameters.
  Net single(cfg, 1ULL), a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL), d(cfg, 1ULL);
  pluss::nn::optim::Adam single_optimizer(single->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  pluss::nn::optim::Adam team_optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallel dp({a.get(), b.get(), c.get(), d.get()}, team_optimizer);
  std::vector<Net*> models{&a, &b, &c, &d};

  const pluss::Series x = pluss::series::randn({16, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({16, 1}, cfg, 3ULL);
  single_optimizer.clear();
  const pluss::Series whole = pluss::nn::losses::MSE(single->forward(x), y);
  whole.reverse();
  single_optimizer.step();
  const pluss::Series team = dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  });
  out.writeln("loss on one device", whole.item<double>(), "loss on four replicas", team.item<double>());
  out.writeln("largest parameter difference", gap(*single.get(), *a.get()).item<double>());
}

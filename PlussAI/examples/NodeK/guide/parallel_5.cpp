// A pitfall: a loss that is a sum over rows, combined as if it were a mean. The default reduction is Mean; for a summed
// loss the step differs from the one-device step by a factor that grows with the replicas, until LossReduction::Sum is set.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  pluss::nn::Dropout drop;
  RegressorImpl(const pluss::Config& cfg, double p)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL), drop(p, 3ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
    module_record("drop", drop);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(drop->forward(hidden->forward(x).tanh())); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series x = pluss::series::randn({16, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({16, 1}, cfg, 2ULL);
  const pluss::nn::losses::MSEOptions sum{.reduction = pluss::nn::LossReduction::Sum};

  Regressor alone(cfg, 0.0);
  pluss::nn::optim::SGD alone_optimizer(alone->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.001});
  alone_optimizer.clear();
  pluss::nn::losses::MSE(alone->forward(x), y, sum).reverse();
  alone_optimizer.step();

  for (const auto reduction : {pluss::nn::LossReduction::Mean, pluss::nn::LossReduction::Sum}) {
    Regressor a(cfg, 0.0), b(cfg, 0.0), c(cfg, 0.0), d(cfg, 0.0);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.001});
    par::DataParallelOptions options;
    options.reduction = reduction;
    par::DataParallel team({a.get(), b.get(), c.get(), d.get()}, optimizer, options);
    std::vector<Regressor*> replicas{&a, &b, &c, &d};
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1], sum);
    });
    const pluss::Series gap = (alone->forward(x) - a->forward(x)).abs().max();
    out.writeln(reduction == pluss::nn::LossReduction::Mean ? "Mean" : "Sum", "largest difference from the one-device step", gap.item<double>());
  }
}

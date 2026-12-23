// A pitfall: dropout. Each replica draws its own masks over its own shard, so the step is not the one-device step even
// though the gradient is combined exactly; with dropout off the two agree.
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
  for (const double p : {0.0, 0.3}) {
    Regressor alone(cfg, p), a(cfg, p), b(cfg, p);
    pluss::nn::optim::SGD alone_optimizer(alone->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    par::DataParallel team({a.get(), b.get()}, optimizer);
    std::vector<Regressor*> replicas{&a, &b};
    alone_optimizer.clear();
    pluss::nn::losses::MSE(alone->forward(x), y).reverse();
    alone_optimizer.step();
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
    alone->eval();
    a->eval();
    out.writeln("dropout", p, "largest difference from the one-device step", (alone->forward(x) - a->forward(x)).abs().max().item<double>());
  }
}

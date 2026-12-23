// A pitfall: a batch with fewer rows than replicas. A shard would be empty, so the step is refused before any replica runs.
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
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Regressor a(cfg, 0.0), b(cfg, 0.0), c(cfg, 0.0), d(cfg, 0.0);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel team({a.get(), b.get(), c.get(), d.get()}, optimizer);
  std::vector<Regressor*> replicas{&a, &b, &c, &d};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };
  // The last batch of an epoch is often short: 3 rows here, for 4 replicas.
  const pluss::Series x = pluss::series::randn({3, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({3, 1}, cfg, 2ULL);
  try {
    (void)team.step(x, y, loss);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

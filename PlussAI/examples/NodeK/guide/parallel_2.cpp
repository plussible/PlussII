// A batch that does not divide evenly: 50 rows over 4 replicas. The shards have 13, 13, 12 and 12 rows and are weighted by
// them, so the step still equals the one-device step.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  explicit RegressorImpl(const pluss::Config& cfg)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(hidden->forward(x).tanh()); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const pluss::Series x = pluss::series::randn({50, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({50, 1}, cfg, 2ULL);

  for (const auto& shard : par::split(x, 4)) out.writeln("shard of", shard.sizes()[0], "rows");

  Regressor alone(cfg), r0(cfg), r1(cfg), r2(cfg), r3(cfg);
  pluss::nn::optim::SGD alone_optimizer(alone->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  pluss::nn::optim::SGD team_optimizer(r0->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel team({r0.get(), r1.get(), r2.get(), r3.get()}, team_optimizer);
  std::vector<Regressor*> replicas{&r0, &r1, &r2, &r3};

  alone_optimizer.clear();
  const pluss::Series loss_alone = pluss::nn::losses::MSE(alone->forward(x), y);
  loss_alone.reverse();
  alone_optimizer.step();
  const pluss::Series loss_team = team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  });
  out.writeln("loss on one device", loss_alone.item<double>(), "on four replicas", loss_team.item<double>());

  // Without the weights the shards would count equally and the gradient would be slightly off: compare the two means of
  // the first parameter's gradient pieces by hand.
  const std::vector<std::vector<pluss::Series>> packs{{pluss::make_series(std::vector<double>{1.0}, {1}, cfg)},
                                                      {pluss::make_series(std::vector<double>{2.0}, {1}, cfg)}};
  out.writeln("equal weights", par::average(packs)[0].items<double>(), "weights 13 and 12", par::average(packs, {13.0, 12.0})[0].items<double>());
}

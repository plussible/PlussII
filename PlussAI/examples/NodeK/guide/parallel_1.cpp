// The same regression trained once on one device and once on four replicas: the results agree.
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
  out.print_defaults(PrintOptions{}.fixed(8));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  // Data: y = sin(x0) + x1 * x2 - 0.5 * x3, 256 rows.
  const pluss::Series x = pluss::series::randn({256, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({256, 1});

  // One device.
  Regressor alone(cfg);
  pluss::nn::optim::Adam alone_optimizer(alone->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});

  // Four replicas: the first is the primary and carries the optimizer.
  Regressor r0(cfg), r1(cfg), r2(cfg), r3(cfg);
  pluss::nn::optim::Adam team_optimizer(r0->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  par::DataParallel team({r0.get(), r1.get(), r2.get(), r3.get()}, team_optimizer);
  std::vector<Regressor*> replicas{&r0, &r1, &r2, &r3};

  for (int step = 1; step <= 30; ++step) {
    alone_optimizer.clear();
    const pluss::Series loss_alone = pluss::nn::losses::MSE(alone->forward(x), y);
    loss_alone.reverse();
    alone_optimizer.step();

    const pluss::Series loss_team = team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
    if (step % 10 == 0) out.writeln("step", step, "loss on one device", loss_alone.item<double>(), "on four replicas", loss_team.item<double>());
  }

  const pluss::Series gap = (alone->forward(x) - r0->forward(x)).abs().max();
  out.writeln("largest difference between the two models' predictions", gap.item<double>());
}

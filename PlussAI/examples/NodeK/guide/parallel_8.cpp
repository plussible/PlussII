// The same regression trained on one GPU and on two GPUs (one replica on each): the results agree, and the program says
// where everything lives.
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
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  out.writeln("devices", pluss::cuda::device_count(), "first two:", pluss::cuda::device_name(0), "and", pluss::cuda::device_name(1));

  // Data: y = sin(x0) + x1 * x2 - 0.5 * x3, 256 rows, on device 0.
  const pluss::Series x = pluss::series::randn({256, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({256, 1});

  // One GPU.
  Regressor alone(cfg);
  pluss::nn::optim::Adam alone_optimizer(alone->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});

  // Two GPUs: replica 0 on device 0 carries the optimizer; replica 1 is built inside a guard for device 1.
  Regressor primary(cfg);
  Regressor second = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Regressor(cfg);
  }();
  pluss::nn::optim::Adam team_optimizer(primary->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  par::DataParallel team({primary.get(), second.get()}, team_optimizer);
  std::vector<Regressor*> replicas{&primary, &second};
  out.writeln("replica 0 on device", primary->parameters().front()->device_index(), "replica 1 on device", second->parameters().front()->device_index());

  double loss_one = 0.0;
  double loss_two = 0.0;
  for (int step = 0; step < 30; ++step) {
    alone_optimizer.clear();
    const pluss::Series whole = pluss::nn::losses::MSE(alone->forward(x), y);
    whole.reverse();
    alone_optimizer.step();
    loss_one = whole.to(pluss::pCPU).item<double>();
    loss_two = team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    }).to(pluss::pCPU).item<double>();
  }
  out.writeln("loss after 30 steps on one GPU", loss_one, "on two GPUs", loss_two);
  const double gap = (alone->forward(x) - primary->forward(x)).abs().max().to(pluss::pCPU).item<double>();
  out.writeln("predictions agree to 1e-10", gap < 1e-10);
}

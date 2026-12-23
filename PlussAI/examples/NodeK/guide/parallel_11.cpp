// Training on the best free GPUs of a machine whose GPUs may not be alike: best_devices picks them, one replica goes on
// each, and the rows are shared by the speed of each device. The result is checked against one GPU.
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
  const std::vector<std::int32_t> devices = pluss::cuda::best_devices(2);
  out.writeln("two best devices are distinct", devices[0] != devices[1]);

  // One replica on each chosen device; the first of them is the primary and carries the optimizer.
  std::vector<Regressor> replicas;
  for (const std::int32_t d : devices) {
    const pluss::cuda::DeviceGuard guard(d);
    replicas.emplace_back(cfg);
  }
  pluss::nn::optim::Adam optimizer(replicas[0]->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  par::DataParallelOptions options;
  options.shards = par::Shards::Speed;
  par::DataParallel team({replicas[0].get(), replicas[1].get()}, optimizer, options);

  // The same model on the primary's device alone, with the whole batch.
  Regressor alone = [&] {
    const pluss::cuda::DeviceGuard guard(devices[0]);
    return Regressor(cfg);
  }();
  pluss::nn::optim::Adam alone_optimizer(alone->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});

  // The batch lives on the primary's device.
  const pluss::cuda::DeviceGuard on_primary(devices[0]);
  const pluss::Series x = pluss::series::randn({256, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({256, 1});
  for (int step = 0; step < 30; ++step) {
    alone_optimizer.clear();
    pluss::nn::losses::MSE(alone->forward(x), y).reverse();
    alone_optimizer.step();
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE(replicas[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
    });
  }
  const double gap = (alone->forward(x) - replicas[0]->forward(x)).abs().max().to(pluss::pCPU).item<double>();
  out.writeln("predictions agree to 1e-10", gap < 1e-10);
}

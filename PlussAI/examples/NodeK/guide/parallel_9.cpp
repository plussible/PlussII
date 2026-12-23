// Two ways to combine the gradients of replicas on different GPUs, and what each needs: the peer route copies each
// replica's gradients to the primary's device; the collective route sums them across the devices. Both give the same step.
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

// Trains 10 steps on two GPUs with the given way of combining, and returns the first parameter's values.
pluss::Series train(par::Reduce how, const pluss::Series& x, const pluss::Series& y, const pluss::Config& cfg) {
  Regressor primary(cfg);
  Regressor second = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Regressor(cfg);
  }();
  pluss::nn::optim::SGD optimizer(primary->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.05});
  par::DataParallelOptions options;
  options.reduce = how;
  par::DataParallel team({primary.get(), second.get()}, optimizer, options);
  std::vector<Regressor*> replicas{&primary, &second};
  for (int step = 0; step < 10; ++step) {
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
  }
  return primary->parameters().front()->detach().clone();
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::randn({64, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({64, 1}, cfg, 2ULL);
  out.writeln("peer access between devices 0 and 1", pluss::cuda::peer_access(0, 1) && pluss::cuda::peer_access(1, 0));
  out.writeln("collective route available", pluss::cuda::collective_available());
  const pluss::Series by_peer = train(par::Reduce::Peer, x, y, cfg);
  if (pluss::cuda::collective_available()) {
    const pluss::Series by_collective = train(par::Reduce::Collective, x, y, cfg);
    out.writeln("peer and collective end within 1e-12", (by_peer - by_collective).abs().max().to(pluss::pCPU).item<double>() < 1e-12);
  }
  const pluss::Series by_auto = train(par::Reduce::Auto, x, y, cfg);
  out.writeln("auto ends within 1e-12 of peer", (by_peer - by_auto).abs().max().to(pluss::pCPU).item<double>() < 1e-12);
}

// Pitfalls of replicas on several GPUs, each with the error that shows it: a model built on the wrong device, replicas
// on different platforms, and a Series of one device used on another.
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
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config gpu = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Config host = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  // 1. A replica on the CPU beside one on a GPU: refused, nothing is moved through the host.
  {
    Regressor a(gpu), b(host);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    try {
      par::DataParallel team({a.get(), b.get()}, optimizer);
    } catch (const pluss::Error& e) {
      out.writeln("mixed platforms:", e.message());
    }
  }

  // 2. Two replicas built on the same device are fine, but the collective route needs a device each.
  {
    Regressor a(gpu), b(gpu);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    par::DataParallelOptions options;
    options.reduce = par::Reduce::Collective;
    par::DataParallel team({a.get(), b.get()}, optimizer, options);
    const pluss::Series x = pluss::series::randn({8, 4}, gpu, 1ULL);
    const pluss::Series y = pluss::series::randn({8, 1}, gpu, 2ULL);
    try {
      (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
        return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
      });
    } catch (const pluss::Error& e) {
      out.writeln("one device twice:", e.message());
    }
  }

  // 3. A Series of device 1 used on the thread of device 0.
  {
    const pluss::Series on_zero = pluss::series::ones({3}, gpu);
    const pluss::Series on_one = on_zero.to(pluss::pCUDA, 1);
    try {
      (void)on_zero.add(on_one);
    } catch (const pluss::Error& e) {
      out.writeln("two devices in one operation:", e.message());
    }
  }
}

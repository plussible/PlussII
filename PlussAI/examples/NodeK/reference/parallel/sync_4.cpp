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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // After changing the primary by hand, sync copies its values to the replica on the other device.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  Net a(cfg, 1ULL);
  Net b = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Net(cfg, 1ULL);
  }();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  a->parameters().front()->detach().fill_(0.5);
  dp.sync();
  out.writeln("replica on device", b->parameters().front()->device_index(), "value", b->parameters().front()->detach().to(pluss::pCPU).sum().item<double>() / static_cast<double>(b->parameters().front()->numel()));
}

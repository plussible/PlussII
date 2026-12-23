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
  // Gradients that live on different devices are combined on the first pack's device.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<std::vector<pluss::Series>> packs;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    packs.push_back({pluss::series::full({3}, d + 1.0, cfg)});
  }
  const auto mean = par::average(packs, {1.0, 3.0});
  out.writeln("device", mean[0].device_index(), "value", mean[0].to(pluss::pCPU).items<double>().front());
}

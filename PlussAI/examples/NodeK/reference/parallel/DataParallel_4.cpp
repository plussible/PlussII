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

struct NormNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::BatchNorm norm;
  pluss::nn::Fusion head;
  explicit NormNetImpl(const pluss::Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 2, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 5ULL}),
        norm(pluss::nn::BatchNormOptions{.channels = 2, .cfg = cfg}),
        head(2 * 4 * 4, 1, true, cfg, 6ULL) {
    module_record("conv", conv);
    module_record("norm", norm);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const {
    return head->forward(norm->forward(conv->forward(x)).reshape({x.sizes()[0], 2 * 4 * 4}));
  }
};
PLUSS_MODULE(NormNet);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Replicas that do not match the primary are refused when the object is built.
  Net primary(cfg, 1ULL);
  Net single(pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU), 1ULL);
  NormNet other(cfg);
  pluss::nn::optim::SGD optimizer(primary->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  try {
    par::DataParallel dp({primary.get(), single.get()}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    par::DataParallel dp({primary.get(), other.get()}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    par::DataParallel dp(std::vector<pluss::nn::Module*>{}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

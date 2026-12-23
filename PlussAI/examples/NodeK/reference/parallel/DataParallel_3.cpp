#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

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
  // A model with a running statistic is refused at the first step unless the buffers are given a policy.
  NormNet a(cfg);
  NormNet b(cfg);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  const pluss::Series x = pluss::series::randn({4, 1, 4, 4}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({4, 1}, cfg, 3ULL);
  std::vector<NormNet*> models{&a, &b};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };
  par::DataParallel refused({a.get(), b.get()}, optimizer);
  try {
    (void)refused.step(x, y, loss);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Primary;
  par::DataParallel accepted({a.get(), b.get()}, optimizer, options);
  out.writeln("loss with BufferPolicy::Primary", accepted.step(x, y, loss).item<double>());
}

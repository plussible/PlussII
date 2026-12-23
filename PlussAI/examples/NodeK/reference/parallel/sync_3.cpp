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
  // Buffers are copied too: the primary's running statistics reach the replica.
  NormNet a(cfg), b(cfg);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Primary;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  *a->buffers()[0] = pluss::series::full({2}, 3.0, cfg);
  dp.sync();
  out.writeln("replica's running mean", b->buffers()[0]->items<double>());
}

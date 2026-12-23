// A convolutional model with batch normalization. Its running statistics depend on how a batch is cut, so a data-parallel
// step needs a buffer policy; this program trains with Average and shows the replicas agree afterwards.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct StripeNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::BatchNorm norm;
  pluss::nn::Fusion head;
  explicit StripeNetImpl(const pluss::Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 4, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 5ULL}),
        norm(pluss::nn::BatchNormOptions{.channels = 4, .cfg = cfg}),
        head(4 * 6 * 6, 1, true, cfg, 6ULL) {
    module_record("conv", conv);
    module_record("norm", norm);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const {
    return head->forward(norm->forward(conv->forward(x)).relu().reshape({x.sizes()[0], 4 * 6 * 6}));
  }
};
PLUSS_MODULE(StripeNet);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU);

  // Pictures of 6 x 6 pixels; the target is the mean brightness of the left half.
  const pluss::Series pictures = pluss::series::randn({32, 1, 6, 6}, cfg, 1ULL);
  const pluss::Series target = pictures.slice(3, 0, 3).reshape({32, 18}).mean(1).reshape({32, 1});

  StripeNet a(cfg), b(cfg);
  pluss::nn::optim::Adam optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  std::vector<StripeNet*> replicas{&a, &b};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };

  par::DataParallel refused({a.get(), b.get()}, optimizer);
  try {
    (void)refused.step(pictures, target, loss);
  } catch (const pluss::Error& e) {
    out.writeln("default policy:", e.message());
  }

  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Average;
  par::DataParallel team({a.get(), b.get()}, optimizer, options);
  for (int step = 1; step <= 20; ++step) {
    const pluss::Series value = team.step(pictures, target, loss);
    if (step % 5 == 0) out.writeln("step", step, "loss", value.item<double>());
  }
  const auto buffers_a = a->named_buffers();
  const auto buffers_b = b->named_buffers();
  for (std::size_t k = 0; k < buffers_a.size(); ++k) {
    out.writeln(buffers_a[k].name, "differs between replicas by", buffers_a[k].series->sub(*buffers_b[k].series).abs().max().item<double>());
  }
}

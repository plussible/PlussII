#include "pluss/ai/ice/models/insight/unet.h"

#include "Ice/models/insight/layers.h"
#include "pluss/ai/interpolate.h"

#include <string>
#include <vector>

namespace pluss::ai::ice::models {
namespace {

namespace nn = ::pluss::nn;

// Two rounds of convolution, norm and ReLU.
class DoubleConv final : public nn::Module {
public:
  DoubleConv(std::int64_t in, std::int64_t out)
      : Module(true), first_(he_conv(in, out, 3)), second_(he_conv(out, out, 3)), first_norm_(out), second_norm_(out) {
    module_record("conv1", first_);
    module_record("bn1", first_norm_);
    module_record("conv2", second_);
    module_record("bn2", second_norm_);
  }

  [[nodiscard]] Series forward(const Series& x) const {
    return second_norm_->forward(second_->forward(first_norm_->forward(first_->forward(x)).relu())).relu();
  }

private:
  nn::Conv2d first_, second_;
  nn::BatchNorm first_norm_, second_norm_;
};

}  // namespace

struct UNet::Net final : nn::Module {
  explicit Net(const UNetOptions& options) : Module(true), last(options.width, options.classes, 1) {
    std::int64_t in = options.channels;
    for (int level = 0; level <= options.depth; ++level) {
      const std::int64_t out = options.width << level;
      down.push_back(std::make_unique<DoubleConv>(in, out));
      module_record("down" + std::to_string(level), *down.back());
      in = out;
    }
    for (int level = options.depth - 1; level >= 0; --level) {
      const std::int64_t out = options.width << level;
      widen.push_back(std::make_unique<nn::ConvTranspose2d>(2 * out, out, 2, nn::ConvTransposeArgs{.stride = 2}));
      up.push_back(std::make_unique<DoubleConv>(2 * out, out));
      module_record("widen" + std::to_string(level), *widen.back());
      module_record("up" + std::to_string(level), *up.back());
    }
    module_record("last", last);
  }

  [[nodiscard]] Series forward(const Series& x) const {
    std::vector<Series> seen;
    Series out = x;
    for (std::size_t level = 0; level < down.size(); ++level) {
      if (level > 0) out = pluss::ai::max_pool2d(out, {.kernel = {2, 2}, .stride = {2, 2}});
      out = down[level]->forward(out);
      seen.push_back(out);
    }
    for (std::size_t i = 0; i < up.size(); ++i) {
      const Series& across = seen[seen.size() - 2 - i];
      Series larger = widen[i]->get()->forward(out);
      // Halving an odd size drops a pixel, which doubling does not bring back.
      if (larger.size(2) != across.size(2) || larger.size(3) != across.size(3)) {
        larger = pluss::ai::interpolate(larger, {across.size(2), across.size(3)});
      }
      out = up[i]->forward(pluss::series::unite(std::vector<Series>{across, larger}, 1));
    }
    return last->forward(out);
  }

  std::vector<std::unique_ptr<DoubleConv>> down;
  std::vector<std::unique_ptr<nn::ConvTranspose2d>> widen;
  std::vector<std::unique_ptr<DoubleConv>> up;
  nn::Conv2d last;
};

UNet::UNet(UNetOptions options) : options_(options) {
  PLUSS_CHECK(options_.classes > 0 && options_.channels > 0 && options_.width > 0 && options_.depth > 0,
              "pluss::ai::ice::models::UNet: classes, channels, width and depth must be positive");
  net_ = std::make_shared<Net>(options_);
  register_module(*net_);
}

Series UNet::forward(const Series& x) const {
  const std::int64_t least = std::int64_t{1} << options_.depth;
  PLUSS_CHECK(x.dim() == 4 && x.size(2) >= least && x.size(3) >= least,
              "pluss::ai::ice::models::UNet: expected [N, channels, height, width], each side at least " +
                  std::to_string(least));
  return static_cast<const Net&>(*net_).forward(x);
}

}  // namespace pluss::ai::ice::models

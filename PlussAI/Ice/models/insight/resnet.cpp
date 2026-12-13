#include "pluss/ai/ice/models/insight/resnet.h"

#include "pluss/ai/ice/io.h"

#include "Ice/models/insight/layers.h"

#include <array>
#include <cmath>
#include <string>

namespace pluss::ai::ice::models {
namespace {

namespace nn = ::pluss::nn;

// One residual block: two 3x3 convolutions, or for the deep networks 1x1, 3x3 and 1x1 with four times the channels out.
class Block final : public nn::Module {
public:
  Block(std::int64_t in, std::int64_t planes, std::int64_t stride, bool bottleneck)
      : Module(true), bottleneck_(bottleneck) {
    const std::int64_t out = planes * (bottleneck ? 4 : 1);
    add_(he_conv(in, planes, bottleneck ? 1 : 3, bottleneck ? 1 : stride), planes);
    add_(he_conv(planes, planes, 3, bottleneck ? stride : 1), planes);
    if (bottleneck) add_(he_conv(planes, out, 1), out);
    // The shortcut needs its own convolution when the block changes the size or the number of channels.
    if (stride != 1 || in != out) {
      down_conv_ = std::make_unique<nn::Conv2d>(he_conv(in, out, 1, stride));
      down_norm_ = std::make_unique<nn::BatchNorm>(out);
      module_record("downsample.0", *down_conv_);
      module_record("downsample.1", *down_norm_);
    }
  }

  [[nodiscard]] Series forward(const Series& x) const {
    Series out = x;
    for (std::size_t i = 0; i < convs_.size(); ++i) {
      out = norms_[i]->get()->forward(convs_[i]->get()->forward(out));
      if (i + 1 < convs_.size()) out = out.relu();
    }
    const Series shortcut = down_conv_ ? down_norm_->get()->forward(down_conv_->get()->forward(x)) : x;
    return (out + shortcut).relu();
  }

private:
  void add_(nn::Conv2d layer, std::int64_t channels) {
    const std::string number = std::to_string(convs_.size() + 1);
    convs_.push_back(std::make_unique<nn::Conv2d>(std::move(layer)));
    norms_.push_back(std::make_unique<nn::BatchNorm>(channels));
    module_record("conv" + number, *convs_.back());
    module_record("bn" + number, *norms_.back());
  }

  bool bottleneck_;
  std::vector<std::unique_ptr<nn::Conv2d>> convs_;
  std::vector<std::unique_ptr<nn::BatchNorm>> norms_;
  std::unique_ptr<nn::Conv2d> down_conv_;
  std::unique_ptr<nn::BatchNorm> down_norm_;
};

// The number of blocks in each of the four stages.
std::array<int, 4> blocks_of(int depth) {
  switch (depth) {
    case 18: return {2, 2, 2, 2};
    case 34: return {3, 4, 6, 3};
    case 50: return {3, 4, 6, 3};
    case 101: return {3, 4, 23, 3};
    case 152: return {3, 8, 36, 3};
    default: PLUSS_FAIL("pluss::ai::ice::models::ResNet: depth is 18, 34, 50, 101 or 152");
  }
}

}  // namespace

struct ResNet::Net final : nn::Module {
  explicit Net(const ResNetOptions& options)
      : Module(true), counts(blocks_of(options.depth)), conv1(he_conv(options.channels, 64, 7, 2)), bn1(64), fc(1, 1) {
    module_record("conv1", conv1);
    module_record("bn1", bn1);
    const bool bottleneck = options.depth >= 50;
        std::int64_t in = 64;
    for (int stage = 0; stage < 4; ++stage) {
      const std::int64_t planes = std::int64_t{64} << stage;
      for (int i = 0; i < counts[stage]; ++i) {
        blocks.push_back(std::make_unique<Block>(in, planes, i == 0 && stage > 0 ? 2 : 1, bottleneck));
        module_record("layer" + std::to_string(stage + 1) + "." + std::to_string(i), *blocks.back());
        in = planes * (bottleneck ? 4 : 1);
      }
    }
    if (options.classes > 0) {
      fc = nn::Fusion(in, options.classes);
      module_record("fc", fc);
    }
  }

  // The output of each of the four stages.
  [[nodiscard]] std::vector<Series> stages(const Series& x) const {
    Series out = bn1->forward(conv1->forward(x)).relu();
    out = pluss::ai::max_pool2d(out, {.kernel = {3, 3}, .stride = {2, 2}, .padding = {1, 1}});
    std::vector<Series> after;
    std::size_t block = 0;
    for (const int count : counts) {
      for (int i = 0; i < count; ++i) out = blocks[block++]->forward(out);
      after.push_back(out);
    }
    return after;
  }

  std::array<int, 4> counts;
  nn::Conv2d conv1;
  nn::BatchNorm bn1;
  std::vector<std::unique_ptr<Block>> blocks;
  nn::Fusion fc;
};

ResNet::ResNet(ResNetOptions options) : options_(options) {
  PLUSS_CHECK(options_.classes >= 0 && options_.channels > 0,
              "pluss::ai::ice::models::ResNet: channels must be positive, and classes not negative");
  net_ = std::make_shared<Net>(options_);
  register_module(*net_);
}

Series ResNet::forward(const Series& x) const {
  PLUSS_CHECK(options_.classes > 0, "pluss::ai::ice::models::ResNet: built with no classes, it only gives features()");
  const auto& net = static_cast<const Net&>(*net_);
  return net.fc->forward(net.stages(x).back().mean(3).mean(2));
}

std::vector<Series> ResNet::features(const Series& x) const {
  auto after = static_cast<const Net&>(*net_).stages(x);
  after.erase(after.begin());
  return after;
}

std::vector<std::int64_t> ResNet::channels() const {
  const std::int64_t grown = options_.depth >= 50 ? 4 : 1;
  return {128 * grown, 256 * grown, 512 * grown};
}

void ResNet::load_pretrained(const std::string& path) {
  PLUSS_CALL_GUARD();
  const auto saved = io::read_safetensors(path);
  nn::Module::Snapshot snapshot = net_->snapshot();
  const auto take = [&](std::vector<nn::Module::SnapshotEntry>& entries) {
    for (auto& entry : entries) {
      const auto found = saved.find(entry.name);
      PLUSS_CHECK(found != saved.end(), "ResNet::load_pretrained: " + path + " has no " + entry.name);
      // The last layer is sized by the number of classes: another task keeps its own.
      const bool head = entry.name.rfind("fc.", 0) == 0;
      if (head && found->second.sizes() != entry.value.sizes()) continue;
      PLUSS_CHECK(found->second.sizes() == entry.value.sizes(),
                  "ResNet::load_pretrained: " + entry.name + " in " + path + " has another shape; check depth and channels");
      entry.value = found->second;
    }
  };
  take(snapshot.parameters);
  take(snapshot.buffers);
  net_->restore(snapshot);
  mark_ready_();
}

}  // namespace pluss::ai::ice::models

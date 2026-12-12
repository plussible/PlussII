// Adopted in part from torchvision.
#pragma once

// Vision transformer (Dosovitskiy et al. 2021), the picture is cut into square patches, each
// becomes a vector, and a transformer encoder lets every patch look at every other. The class is read off an extra
// learned vector that goes through with them.

#include "pluss/ai/ice/model.h"
#include "pluss/nn.h"

#include <cstdint>
#include <memory>

namespace pluss::ai::ice::models {

// The defaults are ViT-B/16. Smaller pictures want a smaller patch, width and depth.
struct VisionTransformerOptions {
  std::int64_t classes = 1000;
  std::int64_t image = 224;  // pictures are square, with this many pixels a side
  std::int64_t patch = 16;   // pixels a side; image must divide by it
  std::int64_t channels = 3;
  std::int64_t width = 768;  // numbers per patch; must divide by heads
  std::int64_t depth = 12;   // encoder layers
  std::int64_t heads = 12;
  std::int64_t mlp = 3072;   // width of the layer between attentions
  double dropout = 0.0;
};

class VisionTransformer final : public Model {
public:
  explicit VisionTransformer(VisionTransformerOptions options = {});

  using Model::forward;
  // Pictures [N, channels, image, image] to class scores [N, classes]. Train it with LossKind::CrossEntropy.
  [[nodiscard]] Series forward(const Series& x) const override;

  // The encoder's output, [N, 1 + patches, width]: the class vector first, then the patches row by row.
  [[nodiscard]] Series features(const Series& x) const;

  [[nodiscard]] const VisionTransformerOptions& options() const noexcept { return options_; }
  [[nodiscard]] pluss::nn::Module& module() noexcept { return *net_; }

  struct Net;

private:
  VisionTransformerOptions options_;
  std::shared_ptr<pluss::nn::Module> net_;
};

}  // namespace pluss::ai::ice::models

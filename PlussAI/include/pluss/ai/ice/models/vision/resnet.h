// Adopted in part from torchvision.
#pragma once

// ResNet (v1.5), with the same names for its values as the common pretrained
// weights, so that they load into it.

#include "pluss/ai/ice/model.h"
#include "pluss/nn.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pluss::ai::ice::models {

struct ResNetOptions {
  int depth = 18;  // 18, 34, 50, 101 or 152
  std::int64_t classes = 1000;  // 0: no last layer, for use as the backbone of another model
  std::int64_t channels = 3;
};

class ResNet final : public Model {
public:
  explicit ResNet(ResNetOptions options = {});

  using Model::forward;
  // Pictures [N, channels, height, width] to scores [N, classes].
  [[nodiscard]] Series forward(const Series& x) const override;

  // What the last three stages give, for models that find things in pictures: 1/8, 1/16 and 1/32 of the picture's
  // size (rounded up), with channels() channels.
  [[nodiscard]] std::vector<Series> features(const Series& x) const;
  [[nodiscard]] std::vector<std::int64_t> channels() const;

  // Pretrained values from a .safetensors file with the standard names. When the model has another number of classes
  // than the file, its last layer keeps its fresh values, ready to be trained; anything else that does not fit raises.
  void load_pretrained(const std::string& path);

  [[nodiscard]] const ResNetOptions& options() const noexcept { return options_; }
  [[nodiscard]] pluss::nn::Module& module() noexcept { return *net_; }

  struct Net;

private:
  ResNetOptions options_;
  std::shared_ptr<pluss::nn::Module> net_;
};

}  // namespace pluss::ai::ice::models

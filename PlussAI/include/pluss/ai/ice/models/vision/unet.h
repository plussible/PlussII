#pragma once

// U-Net: a class for every pixel. The picture is made smaller step by step to see what is in it, then larger again to
// say where, each size being given what was seen at that size on the way down.

#include "pluss/ai/ice/model.h"
#include "pluss/nn.h"

#include <cstdint>
#include <memory>

namespace pluss::ai::ice::models {

struct UNetOptions {
  std::int64_t classes = 2;
  std::int64_t channels = 3;
  std::int64_t width = 64;  // channels at full size; each halving of the size doubles them
  int depth = 4;            // halvings of the size
};

class UNet final : public Model {
public:
  explicit UNet(UNetOptions options = {});

  using Model::forward;
  // Pictures [N, channels, height, width] to scores [N, classes, height, width]. Any size of at least 2^depth will do.
  // Train it with LossKind::PixelCrossEntropy or LossKind::PixelDice.
  [[nodiscard]] Series forward(const Series& x) const override;

  [[nodiscard]] const UNetOptions& options() const noexcept { return options_; }
  [[nodiscard]] pluss::nn::Module& module() noexcept { return *net_; }

  struct Net;

private:
  UNetOptions options_;
  std::shared_ptr<pluss::nn::Module> net_;
};

}  // namespace pluss::ai::ice::models

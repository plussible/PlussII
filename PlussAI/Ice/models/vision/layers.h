#pragma once

// Layers the vision models of Ice share.

#include "pluss/nn.h"
#include "pluss/tils.h"

#include <cmath>
#include <cstdint>

namespace pluss::ai::ice::models {

// A convolution that keeps the size at stride 1, without bias (the norm after it has one), weights drawn as torchvision
// draws them: normal with the variance He chose for the outputs.
inline ::pluss::nn::Conv2d he_conv(std::int64_t in, std::int64_t out, std::int64_t kernel, std::int64_t stride = 1) {
  ::pluss::nn::Conv2d layer(in, out, kernel,
                            ::pluss::nn::ConvArgs{.stride = stride, .padding = kernel / 2, .bias = false});
  const double spread = std::sqrt(2.0 / static_cast<double>(out * kernel * kernel));
  const DisableGrad no_grad;
  auto& weight = layer->weight();
  weight.copy_(pluss::series::randn(weight.sizes(), weight.scalar_type(), ::pluss::tils::next_rng_seed()).mul(spread));
  return layer;
}

}  // namespace pluss::ai::ice::models

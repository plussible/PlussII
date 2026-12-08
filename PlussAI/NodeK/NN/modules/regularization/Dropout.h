#pragma once

#include "../Module.h"

#include "NodeK/models/fusion/Fusion.h"

namespace pluss::ai::nn {

// While training, each value is set to zero with probability p and the rest are scaled up by 1 / (1 - p), so the
// expected value is unchanged. After eval() the input passes through. A seed fixes the sequence of masks; without one
// they follow pluss::rng_seed.
class PLUSS_API DropoutImpl final : public Module {
public:
  explicit DropoutImpl(double p = 0.5, std::uint64_t seed = 0) : p_(p), seed_(seed) {
    PLUSS_CHECK(p_ >= 0.0 && p_ <= 1.0, "pluss::ai::nn::Dropout: p must be in [0, 1]");
  }

  [[nodiscard]] Series forward(const Series& x) const {
    return pluss::ai::dropout(x, p_, is_training(), ::pluss::detail::nn::mask_seed_(seed_, draws_));
  }
  Series operator()(const Series& x) const { return forward(x); }
  DropoutImpl* operator->() noexcept { return this; }
  const DropoutImpl* operator->() const noexcept { return this; }

  [[nodiscard]] double p() const noexcept { return p_; }

private:
  double p_;
  std::uint64_t seed_;
  mutable std::uint64_t draws_ = 0;  // masks drawn so far
};
PLUSS_MODULE_IMPL(Dropout, DropoutImpl);

} // namespace pluss::ai::nn

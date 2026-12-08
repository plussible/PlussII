#pragma once

#include "pluss/nn.h"

namespace pluss::ai::ice {

// Ice keeps a local name for downstream source compatibility, but the
// implementation now delegates to the lower-level NodeK/Series autodiff
// gate so every op in the scope sees the same thread-local no-grad state.
class [[nodiscard]] DisableGrad {
public:
  DisableGrad() noexcept = default;

  template <class Range>
  explicit DisableGrad(const Range&) noexcept {}

  ~DisableGrad() = default;

  DisableGrad(const DisableGrad&) = delete;
  DisableGrad& operator=(const DisableGrad&) = delete;
  DisableGrad(DisableGrad&&) = delete;
  DisableGrad& operator=(DisableGrad&&) = delete;

private:
  pluss::nn::DisableGrad guard_{};
};

} // namespace pluss::ai::ice

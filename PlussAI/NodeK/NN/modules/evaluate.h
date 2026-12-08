#pragma once

// What a training script needs around its loop.

#include "Module.h"

#include "pluss/tils/kit/data_loader.h"

#include <cstdint>

namespace pluss::ai::nn {

// The GPU of this machine (CUDA first, then Metal), or the CPU if it has none.
inline Platform best_platform() {
  if (::pluss::cuda::is_ready()) return ::pluss::pCUDA;
  if (::pluss::mps::is_ready()) return ::pluss::pMPS;
  return ::pluss::pCPU;
}

// The share of labels that are the highest-scoring class: per sample for scores [N, classes], per pixel for
// [N, classes, H, W]. batch.y() holds class numbers, [N] or [N, H, W]. The model is evaluated without gradients and left in the mode it was in.
template <class Model>
double accuracy(Model& model, ::pluss::loader::DataLoader& batches) {
  const ::pluss::DisableGrad no_grad;
  const bool training = model->is_training();
  model->eval();
  std::int64_t right = 0;
  std::int64_t seen = 0;
  for (const auto& batch : batches) {
    const Series guess = model->forward(batch.x()).argmax(1).reshape({-1});
    right += guess.eq(batch.y().to(guess.platform()).reshape({-1}))
                 .to(::pluss::ScalarType::Int64)
                 .sum()
                 .template item<std::int64_t>();
    seen += guess.numel();
  }
  model->train(training);
  PLUSS_CHECK(seen > 0, "nn::accuracy: the loader gave no samples");
  return static_cast<double>(right) / static_cast<double>(seen);
}

}  // namespace pluss::ai::nn

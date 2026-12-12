#pragma once

// A few operations must read values back from the GPU to finish at all: their result is a length or a text that
// depends on the data, they check something and raise, or they read a handful of numbers that steer the algorithm or
// name what a model learned (a chosen split, a converged flag, the class labels). PLUSS_CUDA_FORBID_CPU_MATERIALIZATION
// is there to catch work moving to the CPU unasked, so those reads are let through, on this thread, while one of these
// is alive. A single number is always let through. Keep one around the read itself, never around computation, and never around anything sized by the data.

#include <pluss/export.h>

namespace pluss::detail {

class PLUSS_API ResultRead {
public:
  ResultRead() noexcept;
  ~ResultRead();
  ResultRead(const ResultRead&) = delete;
  ResultRead& operator=(const ResultRead&) = delete;
};

}  // namespace pluss::detail

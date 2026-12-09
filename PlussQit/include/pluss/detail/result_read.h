#pragma once

// A few operations must read values back from the GPU to finish at all: their result is a length or a text that
// depends on the data, or they check something and raise. PLUSS_CUDA_FORBID_CPU_MATERIALIZATION is there to catch work
// moving to the CPU unasked, so those reads are let through, on this thread, while one of these is alive. Keep one
// around the read itself, never around computation.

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

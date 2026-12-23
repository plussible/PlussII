#pragma once

#include "CodeM/core/SeriesSlim.h"

#include <vector>

namespace pluss::codem::native::cuda {

// NCCL, loaded at run time from libnccl.so.2 (PLUSS_NCCL_LIBRARY names another file); not linked, so a machine without
// it only loses this path.
bool collective_available() noexcept;
const char* collective_error_cstr() noexcept;

// Replaces each of `parts` with the sum of all of them: one contiguous Series per device, all of one shape and type, on
// distinct devices. Over NCCL, device to device; raises pluss::Error when NCCL or a path between the devices is missing.
void all_reduce(std::vector<Series>& parts);

}  // namespace pluss::codem::native::cuda

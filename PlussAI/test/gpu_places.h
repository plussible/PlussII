// The GPUs this machine has, so that a test of "the same on a GPU" runs on each of them.
#pragma once

#include <pluss/pluss.h>

#include <string>
#include <vector>

namespace gpu_places {

struct Gpu {
  pluss::Platform platform;
  std::string name;
};

inline std::vector<Gpu> all() {
  std::vector<Gpu> found;
  if (pluss::mps::is_ready()) found.push_back({pluss::pMPS, "mps"});
  if (pluss::cuda::is_ready()) found.push_back({pluss::pCUDA, "cuda"});
  return found;
}

}  // namespace gpu_places

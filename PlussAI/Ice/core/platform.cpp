#include "pluss/ai/ice/platform.h"

namespace pluss::ai::ice {

Platform resolve_platform(TrainPlatform requested) {
  if (requested == TrainPlatform::CPU) {
    return pluss::pCPU;
  }
  if (pluss::cuda::is_ready()) return pluss::pCUDA;
  if (pluss::mps::is_ready()) return pluss::pMPS;
  PLUSS_CHECK(requested != TrainPlatform::GPU,
              "pluss::ai::ice: TrainPlatform::GPU was asked for, but there is no usable GPU: neither CUDA nor MPS is "
              "available to this build of PlussII on this machine. Use TrainPlatform::CPU to train on the CPU, or "
              "TrainPlatform::Auto to use a GPU only when there is one.");
  pluss::validate::warn(
      "pluss::ai::ice: TrainPlatform::Auto found no usable GPU (CUDA or MPS); training on the CPU.");
  return pluss::pCPU;
}

} // namespace pluss::ai::ice

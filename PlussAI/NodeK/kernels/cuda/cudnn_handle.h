#pragma once

#include <cuda_runtime_api.h>
#include <cudnn.h>

#include <map>

namespace pluss::ai::kernels::cudnn {

// One cuDNN handle for each thread and GPU, made on first use and kept, as PyTorch does: cudnnCreate costs far more
// than a convolution. It is never destroyed, because the CUDA context may already be gone when a thread ends.
inline cudnnStatus_t thread_handle(decltype(&cudnnCreate) create, cudnnHandle_t* handle) {
  thread_local std::map<int, cudnnHandle_t> handles;
  int device = 0;
  if (cudaGetDevice(&device) != cudaSuccess) return CUDNN_STATUS_INTERNAL_ERROR;
  if (const auto found = handles.find(device); found != handles.end()) {
    *handle = found->second;
    return CUDNN_STATUS_SUCCESS;
  }
  const cudnnStatus_t status = create(handle);
  if (status == CUDNN_STATUS_SUCCESS) handles.emplace(device, *handle);
  return status;
}

}  // namespace pluss::ai::kernels::cudnn

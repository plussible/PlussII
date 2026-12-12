// A stand-in for the CUDA runtime on a machine without an NVIDIA GPU, used only by the PLUSSQIT_CUDA_EMULATION build.
// "Device" memory is ordinary memory and device::each() runs a kernel body as a loop, so a developer can see which
// operations still leave the device and check what the kernels compute. It says nothing about how they behave on a
// real GPU; that takes a real run.
#pragma once

#include <math.h>

#include <cstddef>
#include <cstdlib>
#include <cstring>

#define __global__
#define __device__
#define __host__
#define __forceinline__ inline

using cudaError_t = int;
inline constexpr cudaError_t cudaSuccess = 0;
inline constexpr unsigned cudaMemAttachGlobal = 1;
enum cudaMemcpyKind { cudaMemcpyHostToDevice, cudaMemcpyDeviceToHost, cudaMemcpyDeviceToDevice };

struct uint4 { unsigned x, y, z, w; };

struct cudaDeviceProp {
  char name[64];
  int major;
  int minor;
  std::size_t totalGlobalMem;
};

inline cudaError_t cudaGetDeviceCount(int* count) { return *count = 1, cudaSuccess; }
inline cudaError_t cudaRuntimeGetVersion(int* version) { return *version = 0, cudaSuccess; }
inline cudaError_t cudaDriverGetVersion(int* version) { return *version = 0, cudaSuccess; }
inline cudaError_t cudaGetDeviceProperties(cudaDeviceProp* properties, int) {
  *properties = cudaDeviceProp{"CUDA emulation (no GPU)", 0, 0, std::size_t{1} << 33};
  return cudaSuccess;
}
inline const char* cudaGetErrorString(cudaError_t error) { return error == cudaSuccess ? "success" : "error"; }
inline cudaError_t cudaDeviceSynchronize() { return cudaSuccess; }
inline cudaError_t cudaGetLastError() { return cudaSuccess; }
inline cudaError_t cudaPeekAtLastError() { return cudaSuccess; }

template <class T>
cudaError_t cudaMalloc(T** pointer, std::size_t bytes) {
  return (*pointer = static_cast<T*>(std::malloc(bytes))) != nullptr ? cudaSuccess : 1;
}
template <class T>
cudaError_t cudaMallocManaged(T** pointer, std::size_t bytes, unsigned = cudaMemAttachGlobal) {
  return cudaMalloc(pointer, bytes);
}
inline cudaError_t cudaFree(void* pointer) { return std::free(pointer), cudaSuccess; }
inline cudaError_t cudaMemcpy(void* to, const void* from, std::size_t bytes, cudaMemcpyKind) {
  return std::memcpy(to, from, bytes), cudaSuccess;
}
inline cudaError_t cudaMemset(void* to, int value, std::size_t bytes) {
  return std::memset(to, value, bytes), cudaSuccess;
}
// The emulated card has the computer's memory to itself, so report a fixed 8 GiB.
inline cudaError_t cudaMemGetInfo(std::size_t* free_bytes, std::size_t* total_bytes) {
  *free_bytes = std::size_t{8} << 30;
  *total_bytes = std::size_t{8} << 30;
  return cudaSuccess;
}

#pragma once

#include <cstddef>
#include <string>
#include <cstdint>
#include <string_view>

namespace pluss::codem::native::cuda {

enum class TransferPolicy : std::uint8_t {
  Strict = 0,
  AllowCpuBridge = 1,
};

bool runtime_available() noexcept;
const char* runtime_error_cstr() noexcept;
std::int32_t device_count() noexcept;
std::int32_t runtime_version() noexcept;
std::int32_t driver_version() noexcept;
const char* primary_device_name() noexcept;
// The name of device `index`, or an empty text when there is no such device.
std::string device_name(std::int32_t index);
// Bytes free and in all on device `index`, read without changing the current device; false when it cannot be read.
bool memory_info(std::int32_t index, std::size_t& free_bytes, std::size_t& total_bytes) noexcept;

// The device this thread computes on and allocates on, as cudaGetDevice reports it. Every CUDA allocation, kernel
// launch and library handle of the thread belongs to it. A Series remembers the device it was allocated on, and a
// kernel refuses a Series of another device (SeriesBase::device_data()), so work on device k runs inside a DeviceGuard(k).
std::int32_t current_device() noexcept;
// Makes `index` the thread's device. False when there is no such device.
bool set_device(std::int32_t index) noexcept;
// Sets the thread's device for a scope and puts the previous one back, as c10::cuda::CUDAGuard does.
class DeviceGuard {
 public:
  explicit DeviceGuard(std::int32_t index);
  ~DeviceGuard();
  DeviceGuard(const DeviceGuard&) = delete;
  DeviceGuard& operator=(const DeviceGuard&) = delete;
 private:
  std::int32_t previous_{-1};
};
// True when device `to` can read the memory of device `from` directly (peer access), which is what a copy between them
// needs. A device always reaches itself.
bool peer_access(std::int32_t to, std::int32_t from) noexcept;
// Copies `nbytes` from device `src_device` to device `dst_device` over the peer link; the data never visits the host.
// False when no peer link exists or the copy failed.
bool copy_peer(void* dst, std::int32_t dst_device, const void* src, std::int32_t src_device, std::size_t nbytes) noexcept;
std::int32_t primary_device_cc_major() noexcept;
std::int32_t primary_device_cc_minor() noexcept;
std::size_t primary_device_global_memory_bytes() noexcept;

bool cublas_provider_available() noexcept;
const char* cublas_provider_error_cstr() noexcept;
bool cusolver_provider_available() noexcept;
const char* cusolver_provider_error_cstr() noexcept;
bool cudnn_provider_available() noexcept;
const char* cudnn_provider_error_cstr() noexcept;

TransferPolicy transfer_policy() noexcept;
bool cpu_bridge_enabled() noexcept;
bool cpu_materialization_forbidden() noexcept;

// CUDA data always lives in unified (managed) memory. GPU kernels reach it through SeriesBase::device_data(). Anything
// else would compute on it on the CPU, and is refused:
// an operation was about to run on the CPU. Raises a pluss::Error.
void note_cpu_fallback(std::string_view op);
// host code is about to read or write CUDA memory (SeriesBase::raw_data()). Waits for the GPU, then reports it as
// above unless a HostScope says it was already reported or asked for.
void note_host_access(const char* function);
// True while a HostScope or a ResultRead says the CPU may read GPU values on this thread.
bool host_access_allowed() noexcept;
class HostScope {
 public:
  HostScope() noexcept;
  ~HostScope();
  HostScope(const HostScope&) = delete;
  HostScope& operator=(const HostScope&) = delete;
};
void synchronize() noexcept;

const char* transfer_policy_name(TransferPolicy policy) noexcept;

bool copy_host_to_device(void* dst, const void* src, std::size_t nbytes) noexcept;
bool copy_device_to_host(void* dst, const void* src, std::size_t nbytes) noexcept;
bool copy_device_to_device(void* dst, const void* src, std::size_t nbytes) noexcept;
bool memset_device(void* dst, int value, std::size_t nbytes) noexcept;
bool allocate_device(void** ptr, std::size_t nbytes) noexcept;
// Why an allocation of `nbytes` just failed, in words for the person running the program: the size asked for, what
// the card has left, and what to do about it.
[[nodiscard]] std::string describe_allocation_failure(std::size_t nbytes);
bool free_device(void* ptr) noexcept;

} // namespace pluss::codem::native::cuda

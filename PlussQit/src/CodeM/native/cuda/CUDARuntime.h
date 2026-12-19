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

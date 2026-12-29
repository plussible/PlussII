#include <cstdio>
#include <string>
#include "CodeM/native/cuda/CUDARuntime.h"

#include <pluss/detail/result_read.h>

#include "CodeM/core/Errors.h"
#include "CodeM/core/GpuFallback.h"

#include <array>
#include <utility>
#include <cctype>
#include <cstdlib>
#include <mutex>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <dlfcn.h>
#define PLUSSQIT_HAS_DLOPEN 1
#else
#define PLUSSQIT_HAS_DLOPEN 0
#endif

#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA
#if __has_include(<cuda_runtime_api.h>)
#include <cuda_runtime_api.h>
#define PLUSSQIT_HAS_CUDA_RUNTIME_API 1
#else
#define PLUSSQIT_HAS_CUDA_RUNTIME_API 0
#endif
#endif

namespace pluss::codem::native::cuda {
namespace {

struct RuntimeContext {
  bool ready{false};
  std::int32_t device_count{0};
  std::int32_t runtime_version{0};
  std::int32_t driver_version{0};
  std::string primary_device_name{};
  std::int32_t primary_cc_major{0};
  std::int32_t primary_cc_minor{0};
  std::size_t primary_global_memory_bytes{0};
  std::string error{};
};

struct ProviderContext {
  bool available{false};
  std::string error{};
};

bool ieq_(const char* a, const char* b) noexcept {
  if (a == nullptr || b == nullptr) return false;
  while (*a != '\0' && *b != '\0') {
    if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b))) {
      return false;
    }
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

bool parse_bool_env_(const char* name, bool default_value) noexcept {
  const char* raw = std::getenv(name);
  if (raw == nullptr || *raw == '\0') {
    return default_value;
  }
  if (ieq_(raw, "1") || ieq_(raw, "true") || ieq_(raw, "yes") || ieq_(raw, "on")) {
    return true;
  }
  if (ieq_(raw, "0") || ieq_(raw, "false") || ieq_(raw, "no") || ieq_(raw, "off")) {
    return false;
  }
  return default_value;
}

RuntimeContext& runtime_ctx_() {
  static RuntimeContext ctx;
  static std::once_flag once;
  std::call_once(once, [&]() {
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA
#if defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
    int count = 0;
    const cudaError_t err = cudaGetDeviceCount(&count);
    if (err != cudaSuccess) {
      const char* err_msg = cudaGetErrorString(err);
      if (err_msg != nullptr) {
        ctx.error = std::string("CUDA runtime unavailable: ") + err_msg;
      } else {
        ctx.error = "CUDA runtime unavailable: cudaGetDeviceCount failed";
      }
      return;
    }
    ctx.device_count = static_cast<std::int32_t>(count);
    if (count <= 0) {
      ctx.error = "CUDA runtime unavailable: no CUDA devices";
      return;
    }
    int runtime_version = 0;
    if (cudaRuntimeGetVersion(&runtime_version) == cudaSuccess) {
      ctx.runtime_version = static_cast<std::int32_t>(runtime_version);
    }
    int driver_version = 0;
    if (cudaDriverGetVersion(&driver_version) == cudaSuccess) {
      ctx.driver_version = static_cast<std::int32_t>(driver_version);
    }
    cudaDeviceProp props{};
    if (cudaGetDeviceProperties(&props, 0) == cudaSuccess) {
      ctx.primary_device_name = props.name;
      ctx.primary_cc_major = static_cast<std::int32_t>(props.major);
      ctx.primary_cc_minor = static_cast<std::int32_t>(props.minor);
      ctx.primary_global_memory_bytes = static_cast<std::size_t>(props.totalGlobalMem);
    }
    ctx.ready = true;
#else
    ctx.error = "CUDA runtime probe enabled but cuda_runtime_api.h is unavailable";
#endif
#else
    ctx.error = "CUDA runtime probe disabled at build (PLUSSQIT_ENABLE_CUDA=OFF)";
#endif
  });
  return ctx;
}

ProviderContext probe_provider_(
    const std::array<const char*, 4>& libs,
    const char* create_sym,
    const char* destroy_sym,
    const char* provider_name) {
  ProviderContext out{};
  if (!runtime_available()) {
    out.error = std::string(provider_name) + " unavailable: " + runtime_error_cstr();
    return out;
  }

#if PLUSSQIT_HAS_DLOPEN
  auto try_candidate = [&](const char* candidate, std::string* why) -> bool {
    if (candidate == nullptr || *candidate == '\0') return false;
    dlerror(); // clear
    void* handle = dlopen(candidate, RTLD_LAZY | RTLD_LOCAL);
    if (handle == nullptr) {
      if (why != nullptr) {
        const char* dlerr = dlerror();
        *why = std::string(provider_name) + " unavailable: failed to open " + candidate +
            (dlerr != nullptr ? std::string(" (") + dlerr + ")" : std::string{});
      }
      return false;
    }
    void* create_fn = dlsym(handle, create_sym);
    void* destroy_fn = dlsym(handle, destroy_sym);
    if (create_fn != nullptr && destroy_fn != nullptr) {
      out.available = true;
      dlclose(handle);
      return true;
    }
    if (why != nullptr) {
      *why = std::string(provider_name) + " unavailable: missing required symbols in " + candidate;
    }
    dlclose(handle);
    return false;
  };

  if (std::string(provider_name) == "cuDNN") {
    const char* explicit_lib = std::getenv("PLUSS_CUDNN_LIBRARY");
    if (explicit_lib == nullptr || *explicit_lib == '\0') {
      explicit_lib = std::getenv("CUDNN_LIBRARY");
    }
#if defined(PLUSS_CUDNN_LIBRARY_DEFAULT)
    if (explicit_lib == nullptr || *explicit_lib == '\0') {
      explicit_lib = PLUSS_CUDNN_LIBRARY_DEFAULT;
    }
#endif
    if (explicit_lib != nullptr && *explicit_lib != '\0') {
      std::string why{};
      if (try_candidate(explicit_lib, &why)) {
        return out;
      }
      out.error = std::move(why);
    }
  }

  for (const char* lib : libs) {
    if (lib == nullptr || *lib == '\0') {
      continue;
    }
    std::string why{};
    if (try_candidate(lib, &why)) {
      return out;
    }
    out.error = std::move(why);
  }
  if (out.error.empty()) {
    out.error = std::string(provider_name) + " unavailable: provider library not found on loader path";
  }
#else
  (void)libs;
  (void)create_sym;
  (void)destroy_sym;
  out.error = std::string(provider_name) + " probe unavailable on this platform";
#endif
  return out;
}

ProviderContext& cublas_ctx_() {
  static ProviderContext ctx;
  static std::once_flag once;
  std::call_once(once, [&]() {
    ctx = probe_provider_(
        std::array<const char*, 4>{
            "libcublas.so.12",
            "libcublas.so.11",
            "libcublas.so",
            nullptr},
        "cublasCreate_v2",
        "cublasDestroy_v2",
        "cuBLAS");
  });
  return ctx;
}

ProviderContext& cusolver_ctx_() {
  static ProviderContext ctx;
  static std::once_flag once;
  std::call_once(once, [&]() {
    ctx = probe_provider_(
        std::array<const char*, 4>{
            "libcusolver.so.11",
            "libcusolver.so.10",
            "libcusolver.so",
            nullptr},
        "cusolverDnCreate",
        "cusolverDnDestroy",
        "cuSOLVER");
  });
  return ctx;
}

ProviderContext& cudnn_ctx_() {
  static ProviderContext ctx;
  static std::once_flag once;
  std::call_once(once, [&]() {
    ctx = probe_provider_(
        std::array<const char*, 4>{
            "libcudnn.so.9",
            "libcudnn.so.8",
            "libcudnn.so",
            nullptr},
        "cudnnCreate",
        "cudnnDestroy",
        "cuDNN");
  });
  return ctx;
}

} // namespace

bool runtime_available() noexcept {
  return runtime_ctx_().ready;
}

const char* runtime_error_cstr() noexcept {
  return runtime_ctx_().error.c_str();
}

std::int32_t device_count() noexcept {
  return runtime_ctx_().device_count;
}

std::int32_t runtime_version() noexcept {
  return runtime_ctx_().runtime_version;
}

std::int32_t driver_version() noexcept {
  return runtime_ctx_().driver_version;
}

const char* primary_device_name() noexcept {
  return runtime_ctx_().primary_device_name.c_str();
}

std::int32_t primary_device_cc_major() noexcept {
  return runtime_ctx_().primary_cc_major;
}

std::int32_t primary_device_cc_minor() noexcept {
  return runtime_ctx_().primary_cc_minor;
}

std::size_t primary_device_global_memory_bytes() noexcept {
  return runtime_ctx_().primary_global_memory_bytes;
}

bool cublas_provider_available() noexcept {
  return cublas_ctx_().available;
}

const char* cublas_provider_error_cstr() noexcept {
  return cublas_ctx_().error.c_str();
}

bool cusolver_provider_available() noexcept {
  return cusolver_ctx_().available;
}

const char* cusolver_provider_error_cstr() noexcept {
  return cusolver_ctx_().error.c_str();
}

bool cudnn_provider_available() noexcept {
  return cudnn_ctx_().available;
}

const char* cudnn_provider_error_cstr() noexcept {
  return cudnn_ctx_().error.c_str();
}

TransferPolicy transfer_policy() noexcept {
  return TransferPolicy::Strict;  // CUDA work never moves to the CPU on its own
}

bool cpu_bridge_enabled() noexcept {
  return transfer_policy() == TransferPolicy::AllowCpuBridge;
}

namespace {
thread_local int result_read_depth = 0;
}

bool cpu_materialization_forbidden() noexcept {
  return result_read_depth == 0 && parse_bool_env_("PLUSS_CUDA_FORBID_CPU_MATERIALIZATION", false);
}

namespace {
thread_local int host_scope_depth = 0;
}

HostScope::HostScope() noexcept { ++host_scope_depth; }
HostScope::~HostScope() { --host_scope_depth; }

void note_cpu_fallback(std::string_view op) {
  PLUSS_FAIL(pluss::codem::gpu_fallback::error_message("CUDA", op));
}

bool host_access_allowed() noexcept { return host_scope_depth > 0 || result_read_depth > 0; }

void note_host_access(const char*) {
  synchronize();
  if (host_scope_depth > 0) return;
  // The function reaching for the values is an internal helper, so the error does not name it.
  note_cpu_fallback({});
}

void synchronize() noexcept {
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  // The host is about to read managed memory that kernels on any device may have written.
  const int count = runtime_ctx_().device_count;
  if (count <= 1) {
    (void)cudaDeviceSynchronize();
    return;
  }
  int previous = 0;
  const bool know_previous = cudaGetDevice(&previous) == cudaSuccess;
  for (int d = 0; d < count; ++d) {
    if (cudaSetDevice(d) == cudaSuccess) (void)cudaDeviceSynchronize();
  }
  if (know_previous) (void)cudaSetDevice(previous);
#endif
}

std::string device_name(std::int32_t index) {
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  cudaDeviceProp props{};
  if (index >= 0 && index < runtime_ctx_().device_count && cudaGetDeviceProperties(&props, index) == cudaSuccess) {
    return props.name;
  }
#else
  (void)index;
#endif
  return {};
}

bool memory_info(std::int32_t index, std::size_t& free_bytes, std::size_t& total_bytes) noexcept {
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  if (!runtime_ctx_().ready || index < 0 || index >= runtime_ctx_().device_count) return false;
  int previous = 0;
  const bool know_previous = cudaGetDevice(&previous) == cudaSuccess;
  bool ok = cudaSetDevice(index) == cudaSuccess && cudaMemGetInfo(&free_bytes, &total_bytes) == cudaSuccess;
  if (know_previous) (void)cudaSetDevice(previous);
  return ok;
#else
  (void)index; (void)free_bytes; (void)total_bytes;
  return false;
#endif
}

std::int32_t current_device() noexcept {
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  int device = 0;
  if (runtime_ctx_().ready && cudaGetDevice(&device) == cudaSuccess) return static_cast<std::int32_t>(device);
#endif
  return 0;
}

bool set_device(std::int32_t index) noexcept {
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  if (!runtime_ctx_().ready || index < 0 || index >= runtime_ctx_().device_count) return false;
  return cudaSetDevice(index) == cudaSuccess;
#else
  (void)index;
  return false;
#endif
}

DeviceGuard::DeviceGuard(std::int32_t index) {
  PLUSS_CHECK(runtime_available(), std::string("pluss::cuda::DeviceGuard: CUDA is not available: ") + runtime_error_cstr());
  PLUSS_CHECK(index >= 0 && index < device_count(),
              "pluss::cuda::DeviceGuard: there is no CUDA device " + std::to_string(index) + "; this machine has " +
                  std::to_string(device_count()));
  previous_ = current_device();
  if (previous_ != index) PLUSS_CHECK(set_device(index), "pluss::cuda::DeviceGuard: cudaSetDevice(" + std::to_string(index) + ") failed");
}

DeviceGuard::~DeviceGuard() {
  if (previous_ >= 0 && current_device() != previous_) (void)set_device(previous_);
}

bool peer_access(std::int32_t to, std::int32_t from) noexcept {
  if (to == from) return true;
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  const int count = runtime_ctx_().device_count;
  if (!runtime_ctx_().ready || to < 0 || from < 0 || to >= count || from >= count) return false;
  int can = 0;
  return cudaDeviceCanAccessPeer(&can, to, from) == cudaSuccess && can != 0;
#else
  return false;
#endif
}

bool copy_peer(void* dst, std::int32_t dst_device, const void* src, std::int32_t src_device, std::size_t nbytes) noexcept {
  if (nbytes == 0) return true;
  if (dst == nullptr || src == nullptr) return false;
#if PLUSSQIT_HAS_CUDA_RUNTIME_API
  if (!peer_access(dst_device, src_device) || !peer_access(src_device, dst_device)) return false;
  // Peer access is switched on from the device that reads, once; asking again answers "already enabled".
  const std::int32_t previous = current_device();
  for (const auto& pair : {std::pair<int, int>{dst_device, src_device}, std::pair<int, int>{src_device, dst_device}}) {
    if (dst_device == src_device) break;
    if (cudaSetDevice(pair.first) != cudaSuccess) return false;
    const cudaError_t status = cudaDeviceEnablePeerAccess(pair.second, 0);
    if (status != cudaSuccess && status != cudaErrorPeerAccessAlreadyEnabled) {
      (void)cudaGetLastError();
      (void)cudaSetDevice(previous);
      return false;
    }
    (void)cudaGetLastError();
  }
  (void)cudaSetDevice(previous);
  // The source device may still be writing what is copied.
  if (cudaSetDevice(src_device) == cudaSuccess) (void)cudaDeviceSynchronize();
  (void)cudaSetDevice(previous);
  bool ok = cudaMemcpyPeer(dst, dst_device, src, src_device, nbytes) == cudaSuccess;
  if (!ok) {
    // Managed memory is addressed uniformly, so the driver can also infer the direction from the two pointers; the peer
    // link checked above is still what carries the bytes.
    (void)cudaGetLastError();
    if (cudaSetDevice(dst_device) == cudaSuccess) ok = cudaMemcpy(dst, src, nbytes, cudaMemcpyDefault) == cudaSuccess;
    if (!ok) (void)cudaGetLastError();
  }
  if (ok && cudaSetDevice(dst_device) == cudaSuccess) {
    // The copy of managed memory can leave the pages where they were and map them; have them on the destination device
    // in one piece now, rather than moved by faults, a page at a time, when the first kernel reads them.
#if defined(CUDART_VERSION) && CUDART_VERSION >= 13000
    cudaMemLocation where{};
    where.type = cudaMemLocationTypeDevice;
    where.id = dst_device;
    (void)cudaMemPrefetchAsync(dst, nbytes, where, 0, nullptr);
#else
    (void)cudaMemPrefetchAsync(dst, nbytes, dst_device, nullptr);
#endif
    (void)cudaGetLastError();
  }
  if (cudaSetDevice(dst_device) == cudaSuccess) (void)cudaDeviceSynchronize();
  (void)cudaSetDevice(previous);
  return ok;
#else
  (void)dst_device; (void)src_device;
  return false;
#endif
}

const char* transfer_policy_name(TransferPolicy policy) noexcept {
  switch (policy) {
    case TransferPolicy::AllowCpuBridge:
      return "AllowCpuBridge";
    case TransferPolicy::Strict:
    default:
      return "Strict";
  }
}

bool copy_host_to_device(void* dst, const void* src, std::size_t nbytes) noexcept {
  if (nbytes == 0) {
    return true;
  }
  if (dst == nullptr || src == nullptr) {
    return false;
  }
  if (!runtime_available()) {
    return false;
  }
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  return cudaMemcpy(dst, src, nbytes, cudaMemcpyHostToDevice) == cudaSuccess;
#else
  return false;
#endif
}

bool copy_device_to_host(void* dst, const void* src, std::size_t nbytes) noexcept {
  if (nbytes == 0) {
    return true;
  }
  if (dst == nullptr || src == nullptr) {
    return false;
  }
  if (!runtime_available()) {
    return false;
  }
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  return cudaMemcpy(dst, src, nbytes, cudaMemcpyDeviceToHost) == cudaSuccess;
#else
  return false;
#endif
}

bool copy_device_to_device(void* dst, const void* src, std::size_t nbytes) noexcept {
  if (nbytes == 0) {
    return true;
  }
  if (dst == nullptr || src == nullptr) {
    return false;
  }
  if (!runtime_available()) {
    return false;
  }
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  return cudaMemcpyAsync(dst, src, nbytes, cudaMemcpyDeviceToDevice, nullptr) == cudaSuccess;
#else
  return false;
#endif
}

bool memset_device(void* dst, int value, std::size_t nbytes) noexcept {
  (void)value;
  if (nbytes == 0) {
    return true;
  }
  if (dst == nullptr) {
    return false;
  }
  if (!runtime_available()) {
    return false;
  }
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  // Queued on the default stream, in order with the kernels around it: the host does not wait for the device to drain.
  return cudaMemsetAsync(dst, value, nbytes, nullptr) == cudaSuccess;
#else
  return false;
#endif
}

#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
namespace {

// Device blocks are kept for reuse when a Series is freed: a fresh managed allocation costs a driver call and page
// faults on its first touch, a reused block costs neither. Sizes round up to four steps per power of two, so a block
// fits any request of the same step.
struct DevicePool {
  std::mutex guard;
  std::map<std::pair<int, std::size_t>, std::vector<void*>> free_blocks;  // by device, then block size: a block is
                                                                          // reused only on the device it was placed on
  std::unordered_map<void*, std::size_t> sizes;                           // every block handed out, by pointer
  std::unordered_map<void*, int> devices;  // the device each block was placed on
  std::size_t cached_bytes{0};
};

DevicePool& device_pool_() {
  static DevicePool* pool = new DevicePool();  // never destroyed: Series may be freed while the program exits
  return *pool;
}

std::size_t block_size_(std::size_t nbytes) {
  if (nbytes <= 512) return 512;
  std::size_t top = 512;
  while (top < nbytes) top <<= 1;           // the power of two at or above nbytes
  const std::size_t step = top >> 3;        // four steps between top / 2 and top, each an eighth of top
  std::size_t size = top - 3 * step;
  while (size < nbytes) size += step;
  return size;
}

constexpr std::size_t kMostCachedBytes = std::size_t{6} << 30;

void release_cached_() {
  DevicePool& pool = device_pool_();
  for (auto& entry : pool.free_blocks) {
    for (void* block : entry.second) {
      pool.sizes.erase(block);
      pool.devices.erase(block);
      (void)cudaFree(block);
    }
  }
  pool.free_blocks.clear();
  pool.cached_bytes = 0;
}

} // namespace
#endif

bool allocate_device(void** ptr, std::size_t nbytes) noexcept {
  if (ptr == nullptr) {
    return false;
  }
  *ptr = nullptr;
  if (nbytes == 0) {
    return true;
  }
  if (!runtime_available()) {
    return false;
  }
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  DevicePool& pool = device_pool_();
  const std::size_t size = block_size_(nbytes);
  int device = 0;
  if (cudaGetDevice(&device) != cudaSuccess) device = 0;
  const std::lock_guard<std::mutex> lock(pool.guard);
  auto found = pool.free_blocks.find({device, size});
  if (found != pool.free_blocks.end() && !found->second.empty()) {
    *ptr = found->second.back();
    found->second.pop_back();
    pool.cached_bytes -= size;
    return true;
  }
  void* fresh = nullptr;
  if (cudaMallocManaged(&fresh, size, cudaMemAttachGlobal) != cudaSuccess) {
    (void)cudaGetLastError();
    release_cached_();  // give the cached blocks back and try once more
    if (cudaMallocManaged(&fresh, size, cudaMemAttachGlobal) != cudaSuccess) {
      (void)cudaGetLastError();
      return false;
    }
  }
  // Have the pages on the device before the first kernel touches them, not faulted in one by one.
  {
#if defined(CUDART_VERSION) && CUDART_VERSION >= 13000
    cudaMemLocation where{};
    where.type = cudaMemLocationTypeDevice;
    where.id = device;
    (void)cudaMemPrefetchAsync(fresh, size, where, 0, nullptr);
#else
    (void)cudaMemPrefetchAsync(fresh, size, device, nullptr);
#endif
  }
  (void)cudaGetLastError();
  pool.sizes[fresh] = size;
  pool.devices[fresh] = device;
  *ptr = fresh;
  return true;
#else
  return false;
#endif
}

std::string describe_allocation_failure(std::size_t nbytes) {
  const auto mebibytes = [](double bytes) {
    char text[64];
    std::snprintf(text, sizeof(text), "%.1f MiB", bytes / (1024.0 * 1024.0));
    return std::string(text);
  };
  std::string message = "the GPU ran out of memory: " + mebibytes(static_cast<double>(nbytes)) + " were asked for";
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  std::size_t free_bytes = 0;
  std::size_t total_bytes = 0;
  if (runtime_available() && cudaMemGetInfo(&free_bytes, &total_bytes) == cudaSuccess) {
    message += " and " + mebibytes(static_cast<double>(free_bytes)) + " of " + mebibytes(static_cast<double>(total_bytes)) +
               " are free";
  }
#endif
  message += ". Use a smaller batch or smaller data, free Series you no longer need, or compute in Float32 instead of "
             "Float64; or run on the CPU.";
  return message;
}

bool free_device(void* ptr) noexcept {
  if (ptr == nullptr) {
    return true;
  }
  if (!runtime_available()) {
    return false;
  }
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && defined(PLUSSQIT_HAS_CUDA_RUNTIME_API) && PLUSSQIT_HAS_CUDA_RUNTIME_API
  DevicePool& pool = device_pool_();
  const std::lock_guard<std::mutex> lock(pool.guard);
  const auto known = pool.sizes.find(ptr);
  if (known == pool.sizes.end()) return cudaFree(ptr) == cudaSuccess;
  const std::size_t size = known->second;
  if (pool.cached_bytes + size > kMostCachedBytes) {
    pool.sizes.erase(known);
    pool.devices.erase(ptr);
    return cudaFree(ptr) == cudaSuccess;
  }
  pool.free_blocks[{pool.devices[ptr], size}].push_back(ptr);
  pool.cached_bytes += size;
  return true;
#else
  return false;
#endif
}

} // namespace pluss::codem::native::cuda

namespace pluss::detail {

ResultRead::ResultRead() noexcept { ++::pluss::codem::native::cuda::result_read_depth; }
ResultRead::~ResultRead() { --::pluss::codem::native::cuda::result_read_depth; }

}  // namespace pluss::detail

#include "CodeM/native/cuda/Collective.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/Series.h"
#include "CodeM/native/cuda/CUDARuntime.h"

#include <cstdlib>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <dlfcn.h>
#define PLUSSQIT_NCCL_DLOPEN 1
#else
#define PLUSSQIT_NCCL_DLOPEN 0
#endif

#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && __has_include(<cuda_runtime_api.h>)
#include <cuda_runtime_api.h>
#define PLUSSQIT_NCCL_CUDA 1
#else
#define PLUSSQIT_NCCL_CUDA 0
#endif

namespace pluss::codem::native::cuda {
namespace {

// The few NCCL types the calls need, as nccl.h defines them (the values are the library's ABI).
using NcclComm = void*;
using NcclResult = int;
constexpr int kNcclSuccess = 0;
constexpr int kNcclSum = 0;
constexpr int kNcclFloat16 = 6;
constexpr int kNcclFloat32 = 7;
constexpr int kNcclFloat64 = 8;
constexpr int kNcclBfloat16 = 9;

struct Api {
  NcclResult (*comm_init_all)(NcclComm*, int, const int*){nullptr};
  NcclResult (*all_reduce)(const void*, void*, std::size_t, int, int, NcclComm, void*){nullptr};
  NcclResult (*group_start)(){nullptr};
  NcclResult (*group_end)(){nullptr};
  const char* (*error_string)(NcclResult){nullptr};
  NcclResult (*comm_destroy)(NcclComm){nullptr};  // optional: absent, the communicators are left to the library
};

struct State {
  bool ready{false};
  std::string error;
  Api api;
  std::mutex guard;
  std::map<std::vector<int>, std::vector<NcclComm>> comms;  // by device list; kept for the life of the program
  std::map<int, void*> streams;                              // one blocking stream per device
};

// Gives the communicators and streams back before the CUDA runtime is torn down, so the program ends cleanly.
void release_all_() noexcept;

State& state_() {
  static State* s = [] {
    auto* made = new State();  // never destroyed: the CUDA context may be gone before a static destructor runs
#if PLUSSQIT_NCCL_DLOPEN
    if (!runtime_available()) {
      made->error = std::string("NCCL unavailable: ") + runtime_error_cstr();
      return made;
    }
    const char* named = std::getenv("PLUSS_NCCL_LIBRARY");
    std::vector<std::string> candidates;
    if (named != nullptr && *named != '\0') candidates.push_back(named);
    candidates.push_back("libnccl.so.2");
    candidates.push_back("libnccl.so");
    std::string why;
    for (const std::string& name : candidates) {
      void* handle = dlopen(name.c_str(), RTLD_LAZY | RTLD_LOCAL);
      if (handle == nullptr) {
        const char* text = dlerror();
        why = "failed to open " + name + (text != nullptr ? std::string(" (") + text + ")" : std::string{});
        continue;
      }
      auto load = [&](auto& fn, const char* symbol) {
        fn = reinterpret_cast<std::decay_t<decltype(fn)>>(dlsym(handle, symbol));
        return fn != nullptr;
      };
      if (load(made->api.comm_init_all, "ncclCommInitAll") && load(made->api.all_reduce, "ncclAllReduce") &&
          load(made->api.group_start, "ncclGroupStart") && load(made->api.group_end, "ncclGroupEnd") &&
          load(made->api.error_string, "ncclGetErrorString")) {
        (void)load(made->api.comm_destroy, "ncclCommDestroy");
        made->ready = true;
        return made;
      }
      why = name + " lacks a function this needs";
    }
    made->error = "NCCL unavailable: " + why + ". Set PLUSS_NCCL_LIBRARY to the path of libnccl.so.2.";
#else
    made->error = "NCCL unavailable: not supported on this platform";
#endif
    return made;
  }();
  return *s;
}

#if PLUSSQIT_NCCL_CUDA
int nccl_type_(ScalarType type) {
  switch (type) {
    case ScalarType::Float32: return kNcclFloat32;
    case ScalarType::Float64: return kNcclFloat64;
    case ScalarType::Float16: return kNcclFloat16;
    case ScalarType::BFloat16: return kNcclBfloat16;
    default: return -1;
  }
}

void check_(const State& s, NcclResult status, const char* what) {
  PLUSS_CHECK(status == kNcclSuccess, std::string("NCCL ") + what + " failed: " + s.api.error_string(status));
}
#endif

void release_all_() noexcept {
  try {
    State& s = state_();
    const std::lock_guard<std::mutex> lock(s.guard);
    if (s.api.comm_destroy != nullptr) {
      for (auto& entry : s.comms) {
        for (NcclComm comm : entry.second) {
          if (comm != nullptr) (void)s.api.comm_destroy(comm);
        }
      }
    }
    s.comms.clear();
#if PLUSSQIT_NCCL_CUDA
    for (auto& entry : s.streams) {
      const DeviceGuard guard(entry.first);
      (void)cudaStreamDestroy(static_cast<cudaStream_t>(entry.second));
    }
#endif
    s.streams.clear();
  } catch (...) {
  }
}

}  // namespace

bool collective_available() noexcept { return state_().ready; }
const char* collective_error_cstr() noexcept { return state_().error.c_str(); }

void all_reduce(std::vector<Series>& parts) {
  PLUSS_CHECK(!parts.empty(), "pluss::cuda::all_reduce: there is nothing to reduce");
  if (parts.size() == 1) return;
  State& s = state_();
  PLUSS_CHECK(s.ready, "pluss::cuda::all_reduce: " + s.error);
#if PLUSSQIT_NCCL_CUDA
  std::vector<int> devices;
  std::set<int> distinct;
  const Series& first = parts.front();
  for (std::size_t i = 0; i < parts.size(); ++i) {
    const Series& p = parts[i];
    PLUSS_CHECK(p.defined() && p.platform() == Platform::CUDA, "pluss::cuda::all_reduce: part " + std::to_string(i) + " is not a CUDA Series");
    PLUSS_CHECK(p.sizes() == first.sizes() && p.scalar_type() == first.scalar_type(),
                "pluss::cuda::all_reduce: part " + std::to_string(i) + " differs in shape or type from part 0");
    PLUSS_CHECK(p.is_contiguous(), "pluss::cuda::all_reduce: part " + std::to_string(i) + " must be contiguous");
    PLUSS_CHECK(distinct.insert(p.device_index()).second,
                "pluss::cuda::all_reduce: two parts live on device " + std::to_string(p.device_index()) + "; each needs its own");
    devices.push_back(p.device_index());
  }
  const int type = nccl_type_(first.scalar_type());
  PLUSS_CHECK(type >= 0, "pluss::cuda::all_reduce: NCCL sums floating-point types only");
  const std::size_t count = static_cast<std::size_t>(first.numel());
  if (count == 0) return;

  std::vector<NcclComm> comms;
  std::vector<void*> streams;
  {
    const std::lock_guard<std::mutex> lock(s.guard);
    auto found = s.comms.find(devices);
    if (found == s.comms.end()) {
      std::vector<NcclComm> made(devices.size(), nullptr);
#ifndef _WIN32
      // Between cards on different PCIe root complexes NCCL stages the data through host memory unless it is told to use
      // the direct link; a value the user has set stays.
      (void)setenv("NCCL_P2P_LEVEL", "SYS", 0);
#endif
      check_(s, s.api.comm_init_all(made.data(), static_cast<int>(devices.size()), devices.data()), "ncclCommInitAll");
      found = s.comms.emplace(devices, std::move(made)).first;
      static const bool registered = (std::atexit(release_all_), true);
      (void)registered;
    }
    comms = found->second;
    for (const int d : devices) {
      auto stream = s.streams.find(d);
      if (stream == s.streams.end()) {
        const DeviceGuard guard(d);
        cudaStream_t made = nullptr;
        PLUSS_CHECK(cudaStreamCreate(&made) == cudaSuccess, "pluss::cuda::all_reduce: no stream on device " + std::to_string(d));
        stream = s.streams.emplace(d, static_cast<void*>(made)).first;
      }
      streams.push_back(stream->second);
    }
  }
  // Whatever wrote the parts has finished before the collective reads them.
  synchronize();
  check_(s, s.api.group_start(), "ncclGroupStart");
  for (std::size_t i = 0; i < parts.size(); ++i) {
    void* data = parts[i].device_data_any();
    const NcclResult status = s.api.all_reduce(data, data, count, type, kNcclSum, comms[i], streams[i]);
    if (status != kNcclSuccess) {
      (void)s.api.group_end();
      check_(s, status, "ncclAllReduce");
    }
  }
  check_(s, s.api.group_end(), "ncclGroupEnd");
  for (std::size_t i = 0; i < parts.size(); ++i) {
    const DeviceGuard guard(devices[i]);
    PLUSS_CHECK(cudaStreamSynchronize(static_cast<cudaStream_t>(streams[i])) == cudaSuccess,
                "pluss::cuda::all_reduce: the reduction on device " + std::to_string(devices[i]) + " did not finish");
  }
#else
  PLUSS_FAIL("pluss::cuda::all_reduce: this build has no CUDA");
#endif
}

}  // namespace pluss::codem::native::cuda

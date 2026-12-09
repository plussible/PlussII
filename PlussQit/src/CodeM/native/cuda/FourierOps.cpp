#include "CodeM/native/cuda/FourierOps.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/Series.h"
#include "CodeM/native/cuda/CUDARuntime.h"

#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && __has_include(<cufft.h>) && __has_include(<dlfcn.h>)
#include <cufft.h>
#include <dlfcn.h>
#define PLUSS_CODEM_HAS_CUFFT 1
#else
#define PLUSS_CODEM_HAS_CUFFT 0
#endif

#include <cstdint>
#include <limits>
#include <list>
#include <mutex>
#include <string>

namespace pluss::codem::native::cuda {

#if PLUSS_CODEM_HAS_CUFFT
namespace {

// A plan holds work memory on the GPU, so only the most recently used ones are kept.
constexpr std::size_t kPlansKept = 16;

struct Cufft {
  decltype(&cufftPlanMany) plan_many{nullptr};
  decltype(&cufftDestroy) destroy{nullptr};
  decltype(&cufftExecC2C) c2c{nullptr};
  decltype(&cufftExecZ2Z) z2z{nullptr};
  decltype(&cufftExecR2C) r2c{nullptr};
  decltype(&cufftExecD2Z) d2z{nullptr};
  bool ready{false};

  Cufft() {
    if (!runtime_available()) return;
    void *handle = nullptr;
    for (const char *name : {"libcufft.so.11", "libcufft.so.10", "libcufft.so"}) {
      handle = dlopen(name, RTLD_LAZY | RTLD_LOCAL);
      if (handle != nullptr) break;
    }
    if (handle == nullptr) return;
    const auto load = [handle](auto &fn, const char *symbol) {
      fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(dlsym(handle, symbol));
      return fn != nullptr;
    };
    ready = load(plan_many, "cufftPlanMany") && load(destroy, "cufftDestroy") && load(c2c, "cufftExecC2C") &&
            load(z2z, "cufftExecZ2Z") && load(r2c, "cufftExecR2C") && load(d2z, "cufftExecD2Z");
  }
};

const Cufft &cufft_() {
  static const Cufft api;
  return api;
}

void ok_(cufftResult result, const char *step) {
  PLUSS_CHECK(result == CUFFT_SUCCESS,
              std::string("cuda::fourier_rows: ") + step + " failed with cuFFT error " +
                  std::to_string(static_cast<int>(result)) +
                  (result == CUFFT_ALLOC_FAILED ? " (out of GPU memory; transform fewer rows at a time)" : ""));
}

struct Plan {
  int length;
  int rows;
  cufftType type;
  cufftHandle handle;
};

// The caller holds the lock for as long as it uses the plan: a cuFFT plan runs one transform at a time.
std::mutex &plan_mutex_() {
  static std::mutex mutex;
  return mutex;
}

cufftHandle plan_for_(int length, int rows, cufftType type) {
  static std::list<Plan> recent;  // newest first
  for (auto it = recent.begin(); it != recent.end(); ++it) {
    if (it->length == length && it->rows == rows && it->type == type) {
      recent.splice(recent.begin(), recent, it);
      return recent.front().handle;
    }
  }
  Plan plan{length, rows, type, 0};
  ok_(cufft_().plan_many(&plan.handle, 1, &plan.length, nullptr, 1, 0, nullptr, 1, 0, type, rows), "planning");
  recent.push_front(plan);
  if (recent.size() > kPlansKept) {
    (void)cufft_().destroy(recent.back().handle);
    recent.pop_back();
  }
  return recent.front().handle;
}

int as_int_(std::int64_t value) {
  PLUSS_CHECK(value <= std::numeric_limits<int>::max(), "cuda::fourier_rows: transform is too large for cuFFT");
  return static_cast<int>(value);
}

} // namespace

bool supports_fourier(const Series &input) noexcept {
  if (!input.defined() || input.platform() != Platform::CUDA || input.numel() == 0 || !cufft_().ready) return false;
  const ScalarType t = input.scalar_type();
  return t == ScalarType::Float32 || t == ScalarType::Float64 || t == ScalarType::Complex64 ||
         t == ScalarType::Complex128;
}

Series fourier_rows(const Series &input, bool forward, bool one_sided) {
  PLUSS_CHECK(supports_fourier(input) && input.dim() == 2 && input.is_contiguous(),
              "cuda::fourier_rows: expected contiguous [rows, length] data on CUDA");
  const ScalarType given = input.scalar_type();
  const bool real = given == ScalarType::Float32 || given == ScalarType::Float64;
  PLUSS_CHECK(one_sided == real && (forward || !one_sided),
              "cuda::fourier_rows: a one-sided transform is forward and takes real input; the others take complex");
  const bool wide = given == ScalarType::Float64 || given == ScalarType::Complex128;
  const int rows = as_int_(input.size(0));
  const int length = as_int_(input.size(1));
  const cufftType type = one_sided ? (wide ? CUFFT_D2Z : CUFFT_R2C) : (wide ? CUFFT_Z2Z : CUFFT_C2C);
  Series out = pluss::codem::factory::empty({input.size(0), one_sided ? input.size(1) / 2 + 1 : input.size(1)},
                                            wide ? ScalarType::Complex128 : ScalarType::Complex64, Platform::CUDA);

  void *from = const_cast<void *>(static_cast<const void *>(input.device_data()));
  void *to = static_cast<void *>(out.device_data());
  const int direction = forward ? CUFFT_FORWARD : CUFFT_INVERSE;
  {
    const std::lock_guard<std::mutex> lock(plan_mutex_());
    const cufftHandle plan = plan_for_(length, rows, type);
    const Cufft &api = cufft_();
    if (type == CUFFT_C2C) {
      ok_(api.c2c(plan, static_cast<cufftComplex *>(from), static_cast<cufftComplex *>(to), direction), "C2C");
    } else if (type == CUFFT_Z2Z) {
      ok_(api.z2z(plan, static_cast<cufftDoubleComplex *>(from), static_cast<cufftDoubleComplex *>(to), direction),
          "Z2Z");
    } else if (type == CUFFT_R2C) {
      ok_(api.r2c(plan, static_cast<cufftReal *>(from), static_cast<cufftComplex *>(to)), "R2C");
    } else {
      ok_(api.d2z(plan, static_cast<cufftDoubleReal *>(from), static_cast<cufftDoubleComplex *>(to)), "D2Z");
    }
  }
  // cuFFT leaves the inverse unscaled.
  return forward ? out : out.mul(1.0 / static_cast<double>(length));
}

#else

bool supports_fourier(const Series &) noexcept { return false; }

Series fourier_rows(const Series &, bool, bool) {
  throw_error("cuda::fourier_rows: this build has no cuFFT");
}

#endif

} // namespace pluss::codem::native::cuda

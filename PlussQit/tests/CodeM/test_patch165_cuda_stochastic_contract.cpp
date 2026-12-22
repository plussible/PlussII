#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace {

class ScopedEnvVar final {
public:
  ScopedEnvVar(const char* key, const char* value) : key_(key) {
    if (const char* old = std::getenv(key_)) {
      old_ = std::string(old);
    }
#if defined(_WIN32)
    _putenv_s(key_, value);
#else
    setenv(key_, value, 1);
#endif
  }

  ~ScopedEnvVar() {
    if (old_.has_value()) {
#if defined(_WIN32)
      _putenv_s(key_, old_->c_str());
#else
      setenv(key_, old_->c_str(), 1);
#endif
    } else {
#if defined(_WIN32)
      _putenv_s(key_, "");
#else
      unsetenv(key_);
#endif
    }
  }

private:
  const char* key_;
  std::optional<std::string> old_;
};

std::vector<float> to_cpu_f32_(const pluss::Series& x) {
  return x.to(pluss::pCPU).to(pluss::ScalarType::Float32).contiguous().flatten(0, -1).items<float>();
}

std::vector<std::int64_t> to_cpu_i64_(const pluss::Series& x) {
  return x.to(pluss::pCPU).to(pluss::ScalarType::Int64).contiguous().flatten(0, -1).items<std::int64_t>();
}

void require_close_f32_(const pluss::Series& got, const pluss::Series& want, float tol = 1.0e-5f) {
  const auto gv = to_cpu_f32_(got);
  const auto wv = to_cpu_f32_(want);
  REQUIRE(gv.size() == wv.size());
  for (std::size_t i = 0; i < gv.size(); ++i) {
    REQUIRE(std::fabs(gv[i] - wv[i]) <= tol);
  }
}

void require_equal_i64_(const pluss::Series& got, const pluss::Series& want) {
  const auto gv = to_cpu_i64_(got);
  const auto wv = to_cpu_i64_(want);
  REQUIRE(gv.size() == wv.size());
  for (std::size_t i = 0; i < gv.size(); ++i) {
    REQUIRE(gv[i] == wv[i]);
  }
}

} // namespace

TEST_CASE("CUDA stochastic baseline capability is runtime-dynamic", "[cuda][stochastic][runtime]") {
  const bool cuda_ready = pluss::cuda::is_ready();
  {
    const ScopedEnvVar baseline_off("PLUSS_CUDA_NATIVE_BASELINE", "0");
    const ScopedEnvVar stochastic_on("PLUSS_CUDA_NATIVE_STOCHASTIC", "1");
    REQUIRE(pluss::cuda::native_stochastic_enabled());
    REQUIRE_FALSE(pluss::cuda::supports_bernoulli_stochastic_baseline(pluss::ScalarType::Float32));
    REQUIRE_FALSE(pluss::cuda::supports_multinomial_stochastic_baseline(pluss::ScalarType::Float32));
  }
  {
    const ScopedEnvVar baseline_on("PLUSS_CUDA_NATIVE_BASELINE", "1");
    const ScopedEnvVar stochastic_off("PLUSS_CUDA_NATIVE_STOCHASTIC", "0");
    REQUIRE_FALSE(pluss::cuda::native_stochastic_enabled());
    REQUIRE_FALSE(pluss::cuda::supports_normal_stochastic_baseline(pluss::ScalarType::Float32));
    REQUIRE_FALSE(pluss::cuda::supports_random_stochastic_baseline(pluss::ScalarType::Int64));
    REQUIRE_FALSE(pluss::cuda::supports_poisson_stochastic_baseline(pluss::ScalarType::Int64));
  }
  {
    const ScopedEnvVar baseline_on("PLUSS_CUDA_NATIVE_BASELINE", "1");
    const ScopedEnvVar stochastic_on("PLUSS_CUDA_NATIVE_STOCHASTIC", "1");
    REQUIRE(pluss::cuda::native_stochastic_enabled());
    REQUIRE(pluss::cuda::supports_bernoulli_stochastic_baseline(pluss::ScalarType::Float32) == cuda_ready);
    REQUIRE(pluss::cuda::supports_normal_stochastic_baseline(pluss::ScalarType::Float32) == cuda_ready);
    REQUIRE_FALSE(pluss::cuda::supports_normal_stochastic_baseline(pluss::ScalarType::Float16));
    REQUIRE_FALSE(pluss::cuda::supports_log_normal_stochastic_baseline(pluss::ScalarType::BFloat16));
    REQUIRE(pluss::cuda::supports_uniform_stochastic_baseline(pluss::ScalarType::Float64) == cuda_ready);
    REQUIRE_FALSE(pluss::cuda::supports_exponential_stochastic_baseline(pluss::ScalarType::Float32));
    REQUIRE_FALSE(pluss::cuda::supports_geometric_stochastic_baseline(pluss::ScalarType::Int64));
    REQUIRE_FALSE(pluss::cuda::supports_cauchy_stochastic_baseline(pluss::ScalarType::Float32));
    REQUIRE(pluss::cuda::supports_random_stochastic_baseline(pluss::ScalarType::Int64) == cuda_ready);
    REQUIRE_FALSE(pluss::cuda::supports_multinomial_stochastic_baseline(pluss::ScalarType::Float32));
    REQUIRE_FALSE(pluss::cuda::supports_poisson_stochastic_baseline(pluss::ScalarType::Int64));
    REQUIRE_FALSE(pluss::cuda::supports_random_stochastic_baseline(pluss::ScalarType::Complex64));
    REQUIRE_FALSE(pluss::cuda::supports_poisson_stochastic_baseline(pluss::ScalarType::Complex64));
  }
}

TEST_CASE("CUDA stochastic strict policy is runtime-dynamic", "[cuda][stochastic][policy][runtime]") {
  {
    const ScopedEnvVar strict_off("PLUSS_CUDA_NATIVE_STOCHASTIC_STRICT", "0");
    REQUIRE_FALSE(pluss::cuda::native_stochastic_strict());
  }
  {
    const ScopedEnvVar strict_on("PLUSS_CUDA_NATIVE_STOCHASTIC_STRICT", "1");
    REQUIRE(pluss::cuda::native_stochastic_strict());
  }
}

TEST_CASE("CUDA strict stochastic factories execute supported lanes without CPU bridge", "[cuda][bridge][policy][stochastic][no_bridge]") {
  const ScopedEnvVar bridge_off("PLUSS_CUDA_ALLOW_CPU_BRIDGE", "0");
  const ScopedEnvVar forbid_materialize("PLUSS_CUDA_FORBID_CPU_MATERIALIZATION", "1");
  const ScopedEnvVar baseline_on("PLUSS_CUDA_NATIVE_BASELINE", "1");
  const ScopedEnvVar stochastic_on("PLUSS_CUDA_NATIVE_STOCHASTIC", "1");
  const ScopedEnvVar strict_on("PLUSS_CUDA_NATIVE_STOCHASTIC_STRICT", "1");

  if (!pluss::cuda::is_ready()) {
    SUCCEED("CUDA runtime unavailable on this host");
    return;
  }

  const auto gpu = pluss::series::ones({2, 3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCUDA));
  REQUIRE(pluss::cuda::supports_normal_stochastic(gpu));
  REQUIRE_FALSE(pluss::cuda::supports_log_normal_stochastic(gpu));
  REQUIRE(pluss::cuda::supports_uniform_stochastic(gpu));
  REQUIRE_FALSE(pluss::cuda::supports_poisson_stochastic(pluss::ScalarType::Int64));

  const auto y = pluss::series::normal(0.0, 1.0, {2, 3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCUDA), /*seed=*/29);
  const auto b = pluss::series::bernoulli({2, 3}, 0.4, pluss::Config{}.with_dtype(pluss::ScalarType::Bool).with_platform(pluss::pCUDA), /*seed=*/31);
  const auto rp = pluss::series::randperm(8, pluss::Config{}.with_dtype(pluss::ScalarType::Int64).with_platform(pluss::pCUDA), /*seed=*/37);

  REQUIRE(y.platform() == pluss::pCUDA);
  REQUIRE(b.platform() == pluss::pCUDA);
  REQUIRE(rp.platform() == pluss::pCUDA);
  REQUIRE(y.storage().location() == pluss::codem::StorageLocation::CudaDevice);
  REQUIRE(b.storage().location() == pluss::codem::StorageLocation::CudaDevice);
  REQUIRE(rp.storage().location() == pluss::codem::StorageLocation::CudaDevice);

  REQUIRE_THROWS(pluss::series::poisson(
      {2, 3},
      2.75,
      pluss::Config{}.with_dtype(pluss::ScalarType::Int64).with_platform(pluss::pCUDA),
      /*seed=*/29));
}


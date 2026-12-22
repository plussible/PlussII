#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <pluss/pluss.h>
#include <pluss/subsp/linearalg/linearalg.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <random>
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

void require_close_(const std::vector<float>& got, const std::vector<float>& want, float tol = 1e-4f) {
  REQUIRE(got.size() == want.size());
  for (std::size_t i = 0; i < got.size(); ++i) {
    REQUIRE(std::fabs(got[i] - want[i]) <= tol);
  }
}

void require_equal_(const std::vector<std::int64_t>& got, const std::vector<std::int64_t>& want) {
  REQUIRE(got.size() == want.size());
  for (std::size_t i = 0; i < got.size(); ++i) {
    REQUIRE(got[i] == want[i]);
  }
}

} // namespace

TEST_CASE("CUDA autodiff parity tracks CPU value and sensitivity baselines", "[cuda][parity][autodiff]") {

  if (!pluss::cuda::is_ready()) {
    SUCCEED("CUDA runtime unavailable on this host");
    return;
  }

  pluss::Series x_cpu =
      pluss::make_series(std::vector<float>{0.5f, -1.25f, 2.0f, 0.1f, -0.4f, 1.7f}, {2, 3});
  pluss::Series x_cuda = x_cpu.to(pluss::pCUDA);
  x_cpu.tracks_slope_(true);
  x_cuda.tracks_slope_(true);

  const pluss::Series idx_cpu = pluss::make_series(std::vector<std::int64_t>{5, 0, 3, 2}, {4});
  const pluss::Series idx_cuda = idx_cpu.to(pluss::pCUDA);

  const pluss::Series flat_cpu = x_cpu.reshape({x_cpu.numel()});
  const pluss::Series flat_cuda = x_cuda.reshape({x_cuda.numel()});
  const pluss::Series loss_cpu = flat_cpu.take(idx_cpu).square().sum().add(x_cpu.sin().mean());
  const pluss::Series loss_cuda = flat_cuda.take(idx_cuda).square().sum().add(x_cuda.sin().mean());

  loss_cpu.reverse();
  loss_cuda.reverse();

  REQUIRE(std::fabs(loss_cuda.to(pluss::pCPU).item<float>() - loss_cpu.item<float>()) <= 2e-4f);
  require_close_(
      x_cuda.sensitivity().to(pluss::pCPU).flatten(0, -1).items<float>(),
      x_cpu.sensitivity().flatten(0, -1).items<float>(),
      3e-4f);
}

TEST_CASE("CUDA autodiff one-shot reverse fails loudly after graph release", "[cuda][parity][autodiff]") {
  const ScopedEnvVar bridge_on("PLUSS_CUDA_ALLOW_CPU_BRIDGE", "1");
  if (!pluss::cuda::is_ready()) {
    SUCCEED("CUDA runtime unavailable on this host");
    return;
  }

  pluss::Series x =
      pluss::make_series(std::vector<float>{1.f, -2.f, 0.5f, 3.f}, {2, 2}).to(pluss::pCUDA);
  x.tracks_slope_(true);
  const pluss::Series loss = x.square().sum();

  loss.reverse(/*keep_graph=*/false);
  x.clear();
  REQUIRE_THROWS_WITH(
      loss.reverse(),
      Catch::Matchers::ContainsSubstring("one-shot reverse pass"));
}

TEST_CASE("CUDA strict parity policy executes supported native routes", "[cuda][parity][policy]") {
  const ScopedEnvVar bridge_on("PLUSS_CUDA_ALLOW_CPU_BRIDGE", "1");
  const ScopedEnvVar baseline_on("PLUSS_CUDA_NATIVE_BASELINE", "1");
  const ScopedEnvVar selection_on("PLUSS_CUDA_NATIVE_SELECTION", "1");
  const ScopedEnvVar selection_strict("PLUSS_CUDA_NATIVE_SELECTION_STRICT", "1");
  const ScopedEnvVar linalg_on("PLUSS_CUDA_NATIVE_LINALG", "1");
  const ScopedEnvVar linalg_strict("PLUSS_CUDA_NATIVE_LINALG_STRICT", "1");
  const ScopedEnvVar indexing_on("PLUSS_CUDA_NATIVE_INDEXING", "1");
  const ScopedEnvVar indexing_strict("PLUSS_CUDA_NATIVE_INDEXING_STRICT", "1");
  const ScopedEnvVar matmul_on("PLUSS_CUDA_NATIVE_MATMUL", "1");
  const ScopedEnvVar matmul_strict("PLUSS_CUDA_NATIVE_MATMUL_STRICT", "1");
  const ScopedEnvVar scatter_on("PLUSS_CUDA_NATIVE_SCATTER_GATHER", "1");
  const ScopedEnvVar scatter_strict("PLUSS_CUDA_NATIVE_SCATTER_GATHER_STRICT", "1");
  const ScopedEnvVar reduction_on("PLUSS_CUDA_NATIVE_REDUCTION", "1");
  const ScopedEnvVar reduction_strict("PLUSS_CUDA_NATIVE_REDUCTION_STRICT", "1");
  const ScopedEnvVar scan_on("PLUSS_CUDA_NATIVE_SCAN", "1");
  const ScopedEnvVar scan_strict("PLUSS_CUDA_NATIVE_SCAN_STRICT", "1");

  if (!pluss::cuda::is_ready()) {
    SUCCEED("CUDA runtime unavailable on this host");
    return;
  }

  const auto x_cpu = pluss::make_series(std::vector<float>{2.f, -1.f, 3.f, 0.f}, {2, 2});
  const auto y_cpu = pluss::make_series(std::vector<float>{1.f, 4.f, -2.f, 5.f}, {2, 2});
  const auto idx_cpu = pluss::make_series(std::vector<std::int64_t>{1, 0}, {2});
  const auto idx2_cpu =
      pluss::make_series(std::vector<std::int64_t>{1, 0, 0, 1}, {2, 2});
  const auto x = x_cpu.to(pluss::pCUDA);
  const auto y = y_cpu.to(pluss::pCUDA);
  const auto idx = idx_cpu.to(pluss::pCUDA);
  const auto idx2 = idx2_cpu.to(pluss::pCUDA);

  require_close_(
      x.sort(/*dim=*/1, /*descending=*/false, /*stable=*/false).to(pluss::pCPU).flatten(0, -1).items<float>(),
      x_cpu.sort(/*dim=*/1, /*descending=*/false, /*stable=*/false).flatten(0, -1).items<float>());
  require_close_(
      pluss::subsp::linearalg::det(x).to(pluss::pCPU).flatten(0, -1).items<float>(),
      pluss::subsp::linearalg::det(x_cpu).flatten(0, -1).items<float>(),
      2e-3f);
  require_close_(x.take(idx).to(pluss::pCPU).flatten(0, -1).items<float>(), x_cpu.take(idx_cpu).flatten(0, -1).items<float>());
  require_close_(x.matmul(y).to(pluss::pCPU).flatten(0, -1).items<float>(), x_cpu.matmul(y_cpu).flatten(0, -1).items<float>());
  require_close_(
      x.scatter(1, idx2, y).to(pluss::pCPU).flatten(0, -1).items<float>(),
      x_cpu.scatter(1, idx2_cpu, y_cpu).flatten(0, -1).items<float>());
  require_close_(
      x.sum(/*dim=*/1, /*keepdim=*/false).to(pluss::pCPU).flatten(0, -1).items<float>(),
      x_cpu.sum(/*dim=*/1, /*keepdim=*/false).flatten(0, -1).items<float>());
  require_close_(
      x.mean(/*dim=*/1, /*keepdim=*/false).to(pluss::pCPU).flatten(0, -1).items<float>(),
      x_cpu.mean(/*dim=*/1, /*keepdim=*/false).flatten(0, -1).items<float>());
  require_close_(
      x.cumsum(/*dim=*/1, /*keepdim=*/false).to(pluss::pCPU).flatten(0, -1).items<float>(),
      x_cpu.cumsum(/*dim=*/1, /*keepdim=*/false).flatten(0, -1).items<float>());
  require_equal_(
      x.argmax(/*dim=*/1, /*keepdim=*/false).to(pluss::pCPU).flatten(0, -1).items<std::int64_t>(),
      x_cpu.argmax(/*dim=*/1, /*keepdim=*/false).flatten(0, -1).items<std::int64_t>());
  require_close_(x.relu().to(pluss::pCPU).flatten(0, -1).items<float>(), x_cpu.relu().flatten(0, -1).items<float>());
  require_close_(x.softmax(1).to(pluss::pCPU).flatten(0, -1).items<float>(), x_cpu.softmax(1).flatten(0, -1).items<float>());
}

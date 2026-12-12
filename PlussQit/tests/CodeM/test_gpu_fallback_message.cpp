#include <catch2/catch_test_macros.hpp>

#include "CodeM/core/GpuFallback.h"

#include <string>

namespace gf = pluss::codem::gpu_fallback;

TEST_CASE("an operation with no GPU kernel is reported in one wording for CUDA and MPS", "[gpu][fallback]") {
  CHECK(gf::error_message("CUDA", "cumsum") ==
        "CUDA: 'cumsum' has no GPU kernel implementation yet. Please move the Series to the CPU with "
        ".to(Platform::CPU), or set PLUSS_CUDA_ALLOW_CPU_BRIDGE=1");
  CHECK(gf::error_message("MPS", "cumsum") ==
        "MPS: 'cumsum' has no GPU kernel implementation yet. Please move the Series to the CPU with "
        ".to(Platform::CPU), or set PLUSS_MPS_ALLOW_CPU_BRIDGE=1");
}

TEST_CASE("the warning for an allowed CPU route is worded the same way", "[gpu][fallback]") {
  CHECK(gf::warning_message("CUDA", "cumsum") ==
        "CUDA: 'cumsum' has no GPU kernel implementation yet, so it runs on the CPU, not the GPU (warned once per "
        "operation; PLUSS_CUDA_ALLOW_CPU_BRIDGE=1 allows it)");
  CHECK(gf::warning_message("MPS", "cumsum") ==
        "MPS: 'cumsum' has no GPU kernel implementation yet, so it runs on the CPU, not the GPU (warned once per "
        "operation; PLUSS_MPS_ALLOW_CPU_BRIDGE=1 allows it)");
}

TEST_CASE("a platform with a switch of its own names that switch", "[gpu][fallback]") {
  CHECK(gf::error_message("MPS", "linearalg::qr", "PLUSS_MPS_LINALG_ALLOW_CPU_BRIDGE").ends_with("or set PLUSS_MPS_LINALG_ALLOW_CPU_BRIDGE=1"));
}

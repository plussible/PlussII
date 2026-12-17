#include <catch2/catch_test_macros.hpp>

#include "CodeM/core/GpuFallback.h"

#include <string>

namespace gf = pluss::codem::gpu_fallback;

TEST_CASE("an operation with no GPU kernel is reported in one wording for CUDA and MPS", "[gpu][fallback]") {
  CHECK(gf::error_message("CUDA", "cumsum") ==
        "CUDA: 'cumsum' has no GPU kernel implementation yet. Please move the Series to the CPU with "
        ".to(Platform::CPU) to run it there");
  CHECK(gf::error_message("MPS", "cumsum") ==
        "MPS: 'cumsum' has no GPU kernel implementation yet. Please move the Series to the CPU with "
        ".to(Platform::CPU) to run it there");
}

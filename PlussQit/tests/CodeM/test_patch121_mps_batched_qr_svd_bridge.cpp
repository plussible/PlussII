#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <vector>

// MPS has no kernel for these solvers, and nothing moves to the CPU to stand in: each call raises.

TEST_CASE("MPS batched QR and SVD raise instead of running on the CPU", "[mps][linearalg][batched][qr][svd]") {
  using namespace pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  const pluss::Series a = pluss::make_series(std::vector<float>{4, 1, 1, 3, 5, 2, 2, 4}, {2, 2, 2}).to(pluss::pMPS);
  CHECK_THROWS_AS(qr_q(a, true), pluss::Error);
  CHECK_THROWS_AS(qr_r(a, true), pluss::Error);
  CHECK_THROWS_AS(svd_u(a, false), pluss::Error);
  CHECK_THROWS_AS(svd_s(a, false), pluss::Error);
  CHECK_THROWS_AS(svd_vh(a, false), pluss::Error);
}

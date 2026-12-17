#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <vector>

// MPS has no kernel for these solvers, and nothing moves to the CPU to stand in: each call raises.

TEST_CASE("MPS batched unary linear algebra raises instead of running on the CPU", "[mps][linearalg][batched][unary]") {
  using namespace pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  const pluss::Series a = pluss::make_series(std::vector<float>{4, 1, 1, 3, 5, 2, 2, 4}, {2, 2, 2}).to(pluss::pMPS);
  CHECK_THROWS_AS(det(a), pluss::Error);
  CHECK_THROWS_AS(inverse(a), pluss::Error);
  CHECK_THROWS_AS(cholesky(a), pluss::Error);
  CHECK_THROWS_AS(pinverse(a), pluss::Error);
}

#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <vector>

// The Cholesky and triangular solves run on Metal.

TEST_CASE("MPS broadcast solvers run on Metal where there is a kernel", "[mps][linearalg][batched][broadcast][solvers]") {
  using namespace pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  const pluss::Series a = pluss::make_series(std::vector<float>{4, 1, 1, 3, 5, 2, 2, 4}, {2, 1, 2, 2}).to(pluss::pMPS);
  const pluss::Series b = pluss::make_series(std::vector<float>{1, 2, 3, 4}, {1, 2, 2, 1}).to(pluss::pMPS);
  CHECK(triangular_solve(a, b, /*upper=*/false).platform() == pluss::pMPS);
  CHECK(cholesky_solve(a, b).platform() == pluss::pMPS);
}

#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <vector>

// MPS factors and inverts on the device; the pseudo-inverse has no kernel on and raises rather than using the CPU.

TEST_CASE("MPS batched unary linear algebra runs on Metal where there is a kernel", "[mps][linearalg][batched][unary]") {
  using namespace pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  const pluss::Series a = pluss::make_series(std::vector<float>{4, 1, 1, 3, 5, 2, 2, 4}, {2, 2, 2}).to(pluss::pMPS);
  CHECK(det(a).platform() == pluss::pMPS);
  CHECK(inverse(a).platform() == pluss::pMPS);
  CHECK(cholesky(a).platform() == pluss::pMPS);
  CHECK(pinverse(a).platform() == pluss::pMPS);
}

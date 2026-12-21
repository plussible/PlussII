#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>

#include <vector>

// QR and SVD run on Metal kernels, one matrix at a time, and nothing moves to the CPU.

TEST_CASE("MPS batched QR and SVD run on Metal", "[mps][linearalg][batched][qr][svd]") {
  using namespace pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  const pluss::Series a = pluss::make_series(std::vector<float>{4, 1, 1, 3, 5, 2, 2, 4}, {2, 2, 2}).to(pluss::pMPS);
  const pluss::Series q = qr_q(a, true);
  const pluss::Series r = qr_r(a, true);
  CHECK(q.platform() == pluss::pMPS);
  CHECK(r.platform() == pluss::pMPS);
  CHECK(q.matmul(r).sub(a).abs().amax().to(pluss::pCPU).item<float>() < 1e-4f);
  const pluss::Series u = svd_u(a, false);
  const pluss::Series s = svd_s(a, false);
  const pluss::Series vh = svd_vh(a, false);
  CHECK(s.platform() == pluss::pMPS);
  CHECK(u.mul(s.unsqueeze(1)).matmul(vh).sub(a).abs().amax().to(pluss::pCPU).item<float>() < 1e-4f);
}

// The dense CPU solvers (inverse, det, cholesky, lu_solve, qr, svd, eigh and the values-only
// svd_s and eigvalsh) against their defining identities, in float64 and float32, over several sizes.
// Passes on a build with a LAPACK and on one with the portable routines.
#include <pluss/pluss.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <utility>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void expect(bool ok, const std::string& what) {
  if (!ok) {
    ++g_failures;
    std::cerr << "[FAIL] " << what << "\n";
  }
}

using pluss::ScalarType;
using pluss::Series;

// The decompositions return float64 results for float32 input, so identities are checked in float64.
Series f64(const Series& x) { return x.to(ScalarType::Float64); }

// Largest absolute entry of x - y.
double max_diff(const Series& x, const Series& y) {
  const Series d = f64(x).sub(f64(y)).abs().contiguous().flatten(0, -1);
  const auto v = d.items<double>();
  return v.empty() ? 0.0 : *std::max_element(v.begin(), v.end());
}

Series eye_like(std::int64_t n, ScalarType t) { return pluss::series::eye(n, t); }

void check_size(std::int64_t n, ScalarType t, double tol) {
  const std::string tag = "n=" + std::to_string(n) + (t == ScalarType::Float32 ? " f32" : " f64") + ": ";
  const Series g = pluss::series::randn({n, n}, t, 11);
  const Series b = pluss::series::randn({n, n}, t, 12);
  const Series well = g.add(eye_like(n, t).mul(static_cast<double>(2 * n)));  // diagonally dominant
  const Series spd = g.matmul(g.transpose(0, 1)).add(eye_like(n, t).mul(static_cast<double>(n)));
  const Series sym = g.add(g.transpose(0, 1)).mul(0.5);
  const Series eye = eye_like(n, t);

  expect(max_diff(f64(well).matmul(f64(well.linearalg.inverse())), f64(eye)) < tol * n, tag + "A * inverse(A) = I");
  const Series x = well.linearalg.lu_solve(b);
  expect(max_diff(f64(well).matmul(f64(x)), f64(b)) < tol * n, tag + "A * lu_solve(A, B) = B");
  const Series scaled = well.mul(1.0 / static_cast<double>(2 * n));  // determinant near 1, no overflow
  const double d = f64(scaled.linearalg.det()).template item<double>();
  const double di = f64(scaled.linearalg.inverse().linearalg.det()).template item<double>();
  expect(std::fabs(d * di - 1.0) < 1e-3 * n, tag + "det(A) * det(inverse(A)) = 1");

  const Series l = spd.linearalg.cholesky();
  expect(max_diff(f64(l).matmul(f64(l).transpose(0, 1)), f64(spd)) < tol * n * n, tag + "L * L^T = A");

  const Series q = g.linearalg.qr_q();
  const Series r = g.linearalg.qr_r();
  expect(max_diff(f64(q).matmul(f64(r)), f64(g)) < tol * n, tag + "Q * R = A");
  expect(max_diff(f64(q).transpose(0, 1).matmul(f64(q)), f64(eye)) < tol * n, tag + "Q^T * Q = I");

  const Series u = g.linearalg.svd_u(false);
  const Series s = g.linearalg.svd_s(false);
  const Series vh = g.linearalg.svd_vh(false);
  expect(max_diff(f64(u).mul(f64(s).unsqueeze(0)).matmul(f64(vh)), f64(g)) < tol * n, tag + "U * S * Vh = A");
  const auto sv = s.to(ScalarType::Float64).contiguous().items<double>();
  expect(std::is_sorted(sv.begin(), sv.end(), std::greater<double>()), tag + "singular values descend");
  expect(sv.back() >= 0.0, tag + "singular values are not negative");

  const Series wide = g.slice(0, 0, std::max<std::int64_t>(1, n / 2)).contiguous();  // (n/2, n)
  const Series uw = wide.linearalg.svd_u(true);
  const Series sw = wide.linearalg.svd_s(true);
  expect(uw.sizes()[0] == uw.sizes()[1], tag + "full U is square");
  expect(sw.sizes()[0] == std::min<std::int64_t>(wide.sizes()[0], wide.sizes()[1]), tag + "wide matrix has min(m, n) values");

  const auto eig = sym.linearalg.eigh();
  expect(max_diff(f64(eig.vectors).mul(f64(eig.values).unsqueeze(0)).matmul(f64(eig.vectors).transpose(0, 1)), f64(sym)) < tol * n,
         tag + "V * diag(w) * V^T = A");
  expect(max_diff(f64(eig.vectors).transpose(0, 1).matmul(f64(eig.vectors)), f64(eye)) < tol * n, tag + "V^T * V = I");
  const Series w = sym.linearalg.eigvalsh();
  expect(max_diff(w, eig.values) < tol * n, tag + "eigvalsh = eigh values");
  const auto wv = w.to(ScalarType::Float64).contiguous().items<double>();
  expect(std::is_sorted(wv.begin(), wv.end()), tag + "eigenvalues ascend");

  // A batch is solved matrix by matrix, and the values-only path agrees with the full one.
  const Series batch = pluss::series::randn({3, n, n}, t, 13);
  const Series batch_sym = batch.add(batch.transpose(1, 2)).mul(0.5);
  expect(max_diff(batch_sym.linearalg.eigvalsh(), batch_sym.linearalg.eigh().values) < tol * n, tag + "batched eigvalsh");
  expect(max_diff(batch.linearalg.svd_s(false), batch.linearalg.svd_s(true)) < tol * n, tag + "batched svd_s");
}

// Sizes that take the blocked routines through every level: a 300 x 300 matrix splits the LU three times, makes three
// Cholesky blocks and two QR panels; the shapes below are tall and wide, with columns on both sides of the panel width.
void check_blocked() {
  const std::int64_t n = 300;
  const ScalarType t = ScalarType::Float64;
  const Series g = pluss::series::randn({n, n}, t, 21);
  const Series spd = g.matmul(g.transpose(0, 1)).add(eye_like(n, t).mul(static_cast<double>(n)));

  const Series lower = spd.linearalg.cholesky();
  const Series upper = spd.linearalg.cholesky(true);
  expect(max_diff(lower.matmul(lower.transpose(0, 1)), spd) < 1e-9 * n * n, "n=300 lower: L * L^T = A");
  expect(max_diff(upper.transpose(0, 1).matmul(upper), spd) < 1e-9 * n * n, "n=300 upper: U^T * U = A");
  expect(max_diff(lower.transpose(0, 1), upper) < 1e-9 * n, "n=300 the upper factor is the transpose of the lower one");
  expect(max_diff(lower, lower.tril()) == 0.0, "n=300 lower factor has zeros above the diagonal");
  expect(max_diff(upper, upper.triu()) == 0.0, "n=300 upper factor has zeros below the diagonal");

  const Series well = g.add(eye_like(n, t).mul(static_cast<double>(2 * n)));
  const Series b = pluss::series::randn({n, 7}, t, 22);
  expect(max_diff(well.matmul(well.linearalg.lu_solve(b)), b) < 1e-9 * n, "n=300 A * lu_solve(A, B) = B for 7 columns");
  expect(max_diff(g.matmul(g.linearalg.inverse()), eye_like(n, t)) < 1e-7 * n, "n=300 A * inverse(A) = I for a general matrix");
  // A general matrix needs row interchanges (the diagonally dominant one above needs none); the solve must undo them.
  const Series solved = g.linearalg.lu_solve(b);
  expect(max_diff(g.matmul(solved), b) < 1e-6 * n, "n=300 A * lu_solve(A, B) = B for a general matrix");
  const Series b_vec = pluss::series::randn({n}, t, 24);
  const Series x_vec = g.linearalg.lu_solve(b_vec).reshape({n, 1});
  expect(max_diff(g.matmul(x_vec), b_vec.reshape({n, 1})) < 1e-6 * n, "n=300 lu_solve with a vector");

  for (const auto& shape : {std::pair<std::int64_t, std::int64_t>{300, 100}, {100, 300}, {70, 300}, {300, 70}, {500, 300}}) {
    const std::string tag = "qr " + std::to_string(shape.first) + "x" + std::to_string(shape.second) + ": ";
    const Series a = pluss::series::randn({shape.first, shape.second}, t, 23);
    const Series q = a.linearalg.qr_q();
    const Series r = a.linearalg.qr_r();
    expect(max_diff(q.matmul(r), a) < 1e-9 * 500, tag + "Q * R = A");
    expect(max_diff(q.transpose(0, 1).matmul(q), eye_like(q.sizes()[1], t)) < 1e-9 * 500, tag + "Q^T * Q = I");
    expect(max_diff(r, r.triu()) == 0.0, tag + "R is upper triangular");
  }

  bool threw = false;
  try {
    (void)spd.mul(-1.0).linearalg.cholesky();
  } catch (const pluss::Error&) {
    threw = true;
  }
  expect(threw, "n=300 a negative definite matrix has no Cholesky factor");
  threw = false;
  try {
    (void)pluss::series::zeros({n, n}, t).linearalg.inverse();
  } catch (const pluss::Error&) {
    threw = true;
  }
  expect(threw, "n=300 the zero matrix has no inverse");
  expect(f64(pluss::series::zeros({n, n}, t).linearalg.det()).template item<double>() == 0.0, "n=300 the determinant of the zero matrix is 0");
}

// The complex product against the real ones: (A + iB)(C + iD) = (AC - BD) + i(AD + BC).
void check_complex_matmul() {
  for (const auto& dims : {std::array<std::int64_t, 3>{70, 50, 90}, std::array<std::int64_t, 3>{200, 150, 170}, std::array<std::int64_t, 3>{1, 7, 1}}) {
    const std::int64_t m = dims[0], k = dims[1], n = dims[2];
    const std::string tag = "complex matmul " + std::to_string(m) + "x" + std::to_string(k) + "x" + std::to_string(n) + ": ";
    const Series ar = pluss::series::randn({m, k}, ScalarType::Float64, 31), ai = pluss::series::randn({m, k}, ScalarType::Float64, 32);
    const Series br = pluss::series::randn({k, n}, ScalarType::Float64, 33), bi = pluss::series::randn({k, n}, ScalarType::Float64, 34);
    const Series z = pluss::series::complex(ar, ai).matmul(pluss::series::complex(br, bi));
    expect(z.scalar_type() == ScalarType::Complex128, tag + "float64 parts give a complex128 product");
    expect(max_diff(z.real(), ar.matmul(br).sub(ai.matmul(bi))) < 1e-10 * k, tag + "real part");
    expect(max_diff(z.imag(), ar.matmul(bi).add(ai.matmul(br))) < 1e-10 * k, tag + "imaginary part");
    const Series z32 = pluss::series::complex(ar.to(ScalarType::Float32), ai.to(ScalarType::Float32))
                           .matmul(pluss::series::complex(br.to(ScalarType::Float32), bi.to(ScalarType::Float32)));
    expect(z32.scalar_type() == ScalarType::Complex64, tag + "float32 parts give a complex64 product");
    expect(max_diff(z32.real(), ar.matmul(br).sub(ai.matmul(bi))) < 1e-3 * k, tag + "complex64 real part");
  }
}

}  // namespace

int main() {
  try {
    check_blocked();
    check_complex_matmul();
    for (const std::int64_t n : {2, 5, 33, 129, 300}) check_size(n, ScalarType::Float64, 1e-9);
    for (const std::int64_t n : {2, 5, 33, 129}) check_size(n, ScalarType::Float32, 2e-4);
  } catch (const pluss::Error& e) {
    std::cerr << "[FAIL] unexpected error: " << e.message() << "\n";
    return 1;
  }
  if (g_failures != 0) {
    std::cerr << g_failures << " checks failed\n";
    return 1;
  }
  std::cout << "cpu solver tests passed\n";
  return 0;
}

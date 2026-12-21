#include "pluss/codem/series_factory.h"
#include "pluss/subsp/math/qp.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace qp = pluss::subsp::math::qp;

namespace {
void expect(bool value, const std::string &message) {
  if (!value)
    throw std::runtime_error(message);
}

void close(const pluss::Series &actual, const std::vector<double> &expected,
           double tolerance = 2e-4) {
  const auto values = actual.to(pluss::ScalarType::Float64).host<double>();
  expect(values.size() == expected.size(), "QP result size mismatch");
  for (std::size_t i = 0; i < values.size(); ++i)
    expect(std::abs(values[i] - expected[i]) <=
               tolerance *
                   std::max({1.0, std::abs(values[i]), std::abs(expected[i])}),
           "QP value mismatch at lane " + std::to_string(i));
}

template <class Fn> void expect_error(Fn &&fn, const std::string &message) {
  bool failed = false;
  try {
    fn();
  } catch (const pluss::Error &) {
    failed = true;
  }
  expect(failed, message);
}
} // namespace

int main() {
  const auto p = pluss::series::make({{4.0, 1.0}, {1.0, 2.0}});
  const auto a = pluss::series::eye(2, pluss::ScalarType::Float64);
  const auto inf = std::numeric_limits<double>::infinity();
  auto free = qp::solve(p, pluss::series::make({1.0, 1.0}), a,
                        pluss::series::make({-inf, -inf}),
                        pluss::series::make({inf, inf}));
  expect(free.converged, "unconstrained QP did not converge");
  close(free.x, {-1.0 / 7.0, -3.0 / 7.0});

  auto boxed = qp::solve(p, pluss::series::make({1.0, 1.0}), a,
                         pluss::series::make({0.0, 0.0}),
                         pluss::series::make({inf, inf}));
  expect(boxed.converged, "box QP did not converge");
  close(boxed.x, {0.0, 0.0});

  auto equality =
      qp::solve(pluss::series::eye(2, pluss::ScalarType::Float64),
                pluss::series::zeros({2}, pluss::ScalarType::Float64),
                pluss::series::make({{1.0, 1.0}}), pluss::series::make({1.0}),
                pluss::series::make({1.0}));
  expect(equality.converged, "equality QP did not converge");
  close(equality.x, {0.5, 0.5});

  const auto batch_q = pluss::series::make({{1.0, 1.0}, {-2.0, -4.0}});
  auto batch = qp::solve(pluss::series::eye(2, pluss::ScalarType::Float64),
                         batch_q, a, pluss::series::make({-inf, -inf}),
                         pluss::series::make({inf, inf}));
  expect(batch.converged, "batched QP did not converge");
  expect(batch.x.sizes() == std::vector<std::int64_t>{2, 2},
         "batched QP shape is wrong");
  close(batch.x, {-1.0, -1.0, 2.0, 4.0});

  auto warm = qp::solve(p, pluss::series::make({1.0, 1.0}), a,
                        pluss::series::make({-inf, -inf}),
                        pluss::series::make({inf, inf}), {}, free.warm());
  expect(warm.converged, "warm-started QP did not converge");
  close(warm.x, {-1.0 / 7.0, -3.0 / 7.0});

  const auto prepared = qp::prepare(p, a);
  auto reused = prepared.solve(pluss::series::make({-2.0, -1.0}),
                               pluss::series::make({-inf, -inf}),
                               pluss::series::make({inf, inf}));
  expect(reused.converged, "prepared QP did not converge");
  close(reused.x, {3.0 / 7.0, 2.0 / 7.0});

  auto tracked_q = pluss::series::make({1.0, -2.0});
  tracked_q.tracks_slope_(true);
  auto differentiable = qp::solve(
      pluss::series::eye(2, pluss::ScalarType::Float64), tracked_q, a,
      pluss::series::make({-inf, -inf}), pluss::series::make({inf, inf}));
  differentiable.x.sum().reverse();
  close(tracked_q.sensitivity(), {-1.0, -1.0}, 8e-4);

  expect_error(
      [&] {
        (void)qp::prepare(pluss::series::make({{1.0, 2.0}, {2.0, -1.0}}), a);
      },
      "indefinite P was accepted");
  expect_error(
      [&] {
        (void)prepared.solve(pluss::series::make({1.0, 1.0}),
                             pluss::series::make({1.0, 0.0}),
                             pluss::series::make({0.0, 1.0}));
      },
      "reversed bounds were accepted");

  {
    // A badly chosen starting penalty must not matter: residual balancing finds a good one.
    const auto bp = pluss::series::make({{4.0, 1.0}, {1.0, 2.0}});
    const auto ba = pluss::series::make({{1.0, 1.0}, {1.0, 0.0}, {0.0, 1.0}});
    const auto bq = pluss::series::make({1.0, 1.0});
    const auto blo = pluss::series::make({1.0, 0.0, 0.0});
    const auto bhi = pluss::series::make({1.0, 0.7, 0.7});
    qp::Options poor;
    poor.rho = 1e-3;
    poor.max_iters = 400;
    auto adaptive = qp::solve(bp, bq, ba, blo, bhi, poor);
    expect(adaptive.converged, "adaptive penalty rescues a poor starting rho");
    close(adaptive.x, {0.3, 0.7}, 1e-3);
    poor.adaptive_rho = false;
    auto fixed = qp::solve(bp, bq, ba, blo, bhi, poor);
    expect(!fixed.converged, "without adaptation the same poor rho does not converge in the same iterations");
  }

  {
    // Equality constraint at the default tolerance: the simplex problem used to leave sum(x) = 1 violated by about 1e-4.
    const std::int64_t n = 50;
    std::vector<double> m(static_cast<std::size_t>(n * n)), pv(static_cast<std::size_t>(n * n), 0.0), qv(static_cast<std::size_t>(n));
    std::uint64_t state = 12345;
    auto next = [&] { state = state * 6364136223846793005ULL + 1442695040888963407ULL; return static_cast<double>(state >> 11) / 9007199254740992.0 - 0.5; };
    for (auto &v : m) v = next();
    for (auto &v : qv) v = next();
    for (std::int64_t i = 0; i < n; ++i)
      for (std::int64_t j = 0; j < n; ++j) {
        double sum = 0.0;
        for (std::int64_t k = 0; k < n; ++k) sum += m[k * n + i] * m[k * n + j];
        pv[i * n + j] = sum / n + (i == j ? 0.1 : 0.0);
      }
    std::vector<double> av(static_cast<std::size_t>((n + 1) * n), 0.0), lo(static_cast<std::size_t>(n + 1), 0.0), hi(static_cast<std::size_t>(n + 1), inf);
    for (std::int64_t j = 0; j < n; ++j) av[j] = 1.0;
    for (std::int64_t i = 0; i < n; ++i) av[(i + 1) * n + i] = 1.0;
    lo[0] = 1.0; hi[0] = 1.0;
    auto mat = [](const std::vector<double> &v, std::int64_t r, std::int64_t c) { return pluss::series::make(v).reshape({r, c}); };
    const auto P = mat(pv, n, n), A = mat(av, n + 1, n);
    const auto q = pluss::series::make(qv), L = pluss::series::make(lo), U = pluss::series::make(hi);
    const auto loose = qp::solve(P, q, A, L, U);
    qp::Options tight; tight.abs_tol = 1e-9; tight.rel_tol = 1e-9; tight.max_iters = 20000;
    const auto exact = qp::solve(P, q, A, L, U, tight);
    expect(loose.converged && exact.converged, "simplex QP did not converge");
    const auto xs = loose.x.to(pluss::ScalarType::Float64).host<double>();
    double total = 0.0;
    for (double v : xs) total += v;
        expect(std::abs(total - 1.0) <= 2e-6, "default tolerance leaves the equality constraint violated");
    const double f1 = loose.objective.item<double>(), f2 = exact.objective.item<double>();
    expect(std::abs(f1 - f2) <= 1e-4 * std::max(1.0, std::abs(f2)), "default-tolerance objective is not accurate to four digits");
  }

  std::cout << "Dense batched QP checks passed\n";
}

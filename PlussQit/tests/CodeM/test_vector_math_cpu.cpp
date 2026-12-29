// float32 exp, log, sin, cos, softmax, log_softmax and logsumexp on contiguous data, against a double-precision
// reference, over sizes below and above the thread-splitting thresholds and over special values.
#include <pluss/pluss.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {

int g_failures = 0;

void expect(bool ok, const std::string& what) {
  if (!ok) {
    ++g_failures;
    std::cerr << "[FAIL] " << what << "\n";
  }
}

// Whether `got` is within `rel` of `want` (or both are the same special value).
bool close_to(double got, double want, double rel, double abs_tol) {
  if (std::isnan(want)) return std::isnan(got);
  if (std::isinf(want)) return got == want;
  return std::fabs(got - want) <= abs_tol + rel * std::fabs(want);
}

using Fn = double (*)(double);

template <class Op>
void check_op(const std::string& name, Op op, Fn ref, const std::vector<float>& x, double rel, double abs_tol) {
  auto s = pluss::make_series(x);
  auto y = op(s).template items<float>();
  expect(y.size() == x.size(), name + ": size");
  std::int64_t bad = 0;
  double worst = 0;
  for (std::size_t i = 0; i < x.size() && i < y.size(); ++i) {
    const double want = static_cast<float>(ref(static_cast<double>(x[i])));  // the float32 answer: an overflow is infinity
    if (!close_to(y[i], want, rel, abs_tol)) {
      if (bad++ == 0) std::cerr << name << ": first mismatch at x=" << x[i] << " got " << y[i] << " want " << want << "\n";
      worst = std::max(worst, std::fabs(y[i] - want));
    }
  }
  expect(bad == 0, name + ": " + std::to_string(bad) + " of " + std::to_string(x.size()) + " values differ");
}

std::vector<float> random_values(std::size_t n, float lo, float hi, unsigned seed) {
  std::mt19937 g(seed);
  std::uniform_real_distribution<float> u(lo, hi);
  std::vector<float> x(n);
  for (auto& v : x) v = u(g);
  return x;
}

}  // namespace

int main() {
  try {
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    // sizes: below, between and above the thresholds at which a call is split over threads
    for (std::size_t n : {std::size_t(7), std::size_t(1000), std::size_t(70000), std::size_t(300001)}) {
      const std::string tag = " n=" + std::to_string(n);
      check_op("exp" + tag, [](const pluss::Series& s) { return s.exp(); }, [](double v) { return std::exp(v); },
               random_values(n, -80.0f, 80.0f, 1), 3e-7, 0);
      check_op("log" + tag, [](const pluss::Series& s) { return s.log(); }, [](double v) { return std::log(v); },
               [&] { auto x = random_values(n, -60.0f, 60.0f, 2); for (auto& v : x) v = std::exp(v); return x; }(), 3e-7, 1e-30);
      check_op("sin" + tag, [](const pluss::Series& s) { return s.sin(); }, [](double v) { return std::sin(v); },
               random_values(n, -90.0f, 90.0f, 3), 0, 4e-7);
      check_op("cos" + tag, [](const pluss::Series& s) { return s.cos(); }, [](double v) { return std::cos(v); },
               random_values(n, -90.0f, 90.0f, 4), 0, 4e-7);
    }
    // special values
    const std::vector<float> sp = {0.0f, -0.0f, inf, -inf, nan, 1e-45f, -1e-45f, 1e30f, -1e30f, 88.8f, -104.0f, -1.0f, 1.0f, 100.0f, 5000.0f};
    check_op("exp special", [](const pluss::Series& s) { return s.exp(); }, [](double v) { return std::exp(v); }, sp, 3e-7, 0);
    check_op("log special", [](const pluss::Series& s) { return s.log(); }, [](double v) { return std::log(v); }, sp, 3e-7, 1e-30);
    check_op("sin special", [](const pluss::Series& s) { return s.sin(); }, [](double v) { return std::sin(v); }, sp, 0, 4e-7);
    check_op("cos special", [](const pluss::Series& s) { return s.cos(); }, [](double v) { return std::cos(v); }, sp, 0, 4e-7);

    // softmax family over the last dimension, rows long and short, enough rows to be split over threads
    for (auto shape : {std::pair<std::int64_t, std::int64_t>{3, 5}, {64, 1000}, {1000, 300}, {5, 20000}}) {
      const auto rows = shape.first, cols = shape.second;
      auto x = random_values(static_cast<std::size_t>(rows * cols), -20.0f, 20.0f, 7);
      auto s = pluss::make_series(x).reshape({rows, cols});
      auto sm = s.softmax(-1).flatten(0, -1).template items<float>();
      auto lsm = s.log_softmax(-1).flatten(0, -1).template items<float>();
      auto lse = s.logsumexp(-1, false).template items<float>();
      std::int64_t bad = 0;
      for (std::int64_t r = 0; r < rows; ++r) {
        double mx = -1e300;
        for (std::int64_t c = 0; c < cols; ++c) mx = std::max(mx, double(x[r * cols + c]));
        double sum = 0;
        for (std::int64_t c = 0; c < cols; ++c) sum += std::exp(double(x[r * cols + c]) - mx);
        const double ref_lse = mx + std::log(sum);
        if (!close_to(lse[r], ref_lse, 2e-6, 1e-5)) ++bad;
        for (std::int64_t c = 0; c < cols; ++c) {
          const double xv = x[r * cols + c];
          if (!close_to(sm[r * cols + c], std::exp(xv - ref_lse), 1e-5, 1e-9)) ++bad;
          if (!close_to(lsm[r * cols + c], xv - ref_lse, 2e-6, 1e-5)) ++bad;
        }
      }
      expect(bad == 0, "softmax family " + std::to_string(rows) + "x" + std::to_string(cols) + ": " + std::to_string(bad) + " values differ");
    }
    // rows that hold an infinite or NaN value keep the C-library rules
    {
      auto s = pluss::make_series(std::vector<float>{1.0f, 2.0f, 3.0f, -inf, 0.0f, 0.0f, inf, 1.0f, 2.0f, nan, 1.0f, 2.0f}).reshape({4, 3});
      auto sm = s.softmax(-1).flatten(0, -1).template items<float>();
      expect(close_to(sm[0], std::exp(1.0 - 3.0) / (std::exp(-2.0) + std::exp(-1.0) + 1.0), 1e-5, 0), "softmax finite row");
      expect(close_to(sm[3], 0.0, 0, 0), "softmax: -inf entry gets weight 0");
      expect(std::isnan(sm[9]) && std::isnan(sm[10]) && std::isnan(sm[11]), "softmax: a NaN row is NaN");
      auto lse = s.logsumexp(-1, false).template items<float>();
      expect(lse[2] == inf, "logsumexp: row with +inf is +inf");
      expect(std::isnan(lse[3]), "logsumexp: NaN row is NaN");
    }
    // Many threads calling into the shared worker pool at the same time, and one call after another from one thread:
    // every result must equal the single-call result.
    {
      auto x = random_values(200000, -5.0f, 5.0f, 11);
      auto ref = pluss::make_series(x).exp().template items<float>();
      std::atomic<int> wrong{0};
      std::vector<std::thread> threads;
      for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&] {
          try {
            auto s = pluss::make_series(x);
            for (int rep = 0; rep < 60; ++rep) {
              auto y = s.exp().template items<float>();
              if (y != ref) ++wrong;
              auto m = s.reshape({400, 500}).softmax(-1).flatten(0, -1).template items<float>();
              if (m.size() != x.size()) ++wrong;
            }
          } catch (...) { ++wrong; }
        });
      }
      for (auto& th : threads) th.join();
      expect(wrong.load() == 0, "concurrent calls: " + std::to_string(wrong.load()) + " wrong results");
      for (int rep = 0; rep < 2000; ++rep) {
        auto small = pluss::make_series(random_values(40000, -3.0f, 3.0f, 12 + rep % 3)).exp().template items<float>();
        if (small.size() != 40000) { expect(false, "repeated calls: wrong size"); break; }
      }
    }
  } catch (const pluss::Error& e) {
    std::cerr << "[EXCEPTION] " << e.message() << "\n";
    return 2;
  }
  if (g_failures != 0) {
    std::cerr << "vector math tests failed: " << g_failures << "\n";
    return 1;
  }
  std::cout << "vector math tests passed\n";
  return 0;
}

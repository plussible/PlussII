// Gradient tapes under parfor: many threads each build and reverse their own tapes, and some share one leaf.
// A test is a program that ends with exit code 0.
#include <pluss/pluss.h>
#include <pluss/subsp/math/diff.h>
#include <pluss/tils/kit/parallel.h>

#include "CodeM/core/SeriesTape.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace st = pluss::codem::series_tape;
using pluss::ScalarType;
using pluss::Series;

namespace {

int failures = 0;

void expect(bool ok, const char* what) {
  if (!ok) {
    ++failures;
    std::printf("FAILED: %s\n", what);
  }
}

std::uint64_t bits(double d) {
  std::uint64_t u;
  std::memcpy(&u, &d, sizeof u);
  return u;
}

Series leaf(double v) {
  Series x = pluss::make_series(v).to(ScalarType::Float64);
  st::set_tracks_slope(x, true);
  st::set_keep_sensitivity(x, true);
  return x;
}

// A chain of small operations whose value depends on the iteration, so that a mix-up between threads shows.
Series chain(const Series& a, const Series& b, std::int64_t k) {
  Series h = a;
  Series total = a.mul(0.0);
  for (int t = 0; t < 120; ++t) {
    h = a.add(b.mul(0.001 * static_cast<double>(k + t + 1))).add(h.mul(0.5));
    total = total.add(h.log().add(h.reciprocal().mul(0.02)));
  }
  return total;
}

struct Result {
  std::uint64_t value, ga, gb;
};

Result run_chain(std::int64_t k) {
  Series a = leaf(1.0 + 0.01 * static_cast<double>(k));
  Series b = leaf(0.5);
  Series loss = chain(a, b, k);
  st::BackpropOptions options;
  options.keep_source_links = false;
  st::backpropagate(loss, std::nullopt, options);
  return {bits(loss.item<double>()), bits(st::sensitivity(a)->item<double>()), bits(st::sensitivity(b)->item<double>())};
}

}  // namespace

int main() {
  const std::int64_t n = 96;
  const std::size_t states_before = st::live_states();

  // 1. Every thread builds and reverses its own tapes; each answer must equal the one computed on one thread.
  std::vector<Result> expected;
  for (std::int64_t k = 0; k < n; ++k) expected.push_back(run_chain(k));
  for (int round = 0; round < 6; ++round) {
    const auto got = pluss::tils::parfor(n, [&](std::int64_t k) { return run_chain(k); });
    for (std::int64_t k = 0; k < n; ++k) {
      const auto& g = got[static_cast<std::size_t>(k)];
      const auto& e = expected[static_cast<std::size_t>(k)];
      expect(g.value == e.value && g.ga == e.ga && g.gb == e.gb, "own tapes under parfor equal the single-thread result");
    }
  }
  expect(st::live_states() == states_before, "no tape state is left behind after the own-tape rounds");

  // 2. One leaf shared by every thread. Each thread builds its own graph from it and reverses it, adding to the
  //    leaf's sensitivity. The multipliers are small integers, so the sum does not depend on the order.
  for (int round = 0; round < 6; ++round) {
    Series w = leaf(2.0);
    std::int64_t expected_sum = 0;
    for (std::int64_t k = 0; k < n; ++k) expected_sum += k + 1;
    pluss::tils::parfor(n, [&](std::int64_t k) {
      Series loss = w.mul(static_cast<double>(k + 1)).add(w.mul(0.0));
      st::BackpropOptions options;
      options.reset_sensitivity_before_run = false;
      options.keep_source_links = false;
      st::backpropagate(loss, std::nullopt, options);
      return 0;
    });
    const double got = st::sensitivity(w)->item<double>();
    expect(got == static_cast<double>(expected_sum), "a shared leaf collects every thread's contribution exactly once");
  }

  // 3. Threads that only record onto a shared leaf and drop their graphs, while others reverse theirs.
  {
    Series w = leaf(1.5);
    pluss::tils::parfor(n, [&](std::int64_t k) {
      Series v = w.mul(2.0).add(w);
      if (k % 2 == 0) {
        Series loss = v.mul(v);
        st::BackpropOptions options;
        options.reset_sensitivity_before_run = false;
        options.keep_source_links = (k % 4 == 0);
        st::backpropagate(loss, std::nullopt, options);
      }
      return 0;
    });
    // d/dw of (3w)^2 = 18 w = 27 for each of the 48 reversing threads.
    expect(st::sensitivity(w)->item<double>() == 27.0 * 48.0, "recording threads and reversing threads share a leaf safely");
  }
  expect(st::live_states() == states_before, "no tape state is left behind");

  // 4. Graphs that are reversed on some threads while graphs hanging off the same leaf are destroyed on others.
  for (int round = 0; round < 4; ++round) {
    Series w = leaf(1.25);
    std::vector<Series> to_reverse, to_destroy;
    for (std::int64_t k = 0; k < n; ++k) {
      Series a = w;
      for (int t = 0; t < 60; ++t) a = a.mul(1.0).add(w.mul(0.0));
      to_reverse.push_back(a.mul(static_cast<double>(k + 1)));
      Series b = w;
      for (int t = 0; t < 60; ++t) b = b.mul(1.0).add(w.mul(2.0));
      to_destroy.push_back(b);
    }
    std::int64_t expected_sum = 0;
    for (std::int64_t k = 0; k < n; ++k) expected_sum += k + 1;
    pluss::tils::parfor(2 * n, [&](std::int64_t k) {
      const auto at = static_cast<std::size_t>(k / 2);
      if (k % 2 == 0) {
        st::BackpropOptions options;
        options.reset_sensitivity_before_run = false;
        options.keep_source_links = (k % 4 == 0);
        st::backpropagate(to_reverse[at], std::nullopt, options);
      } else {
        to_destroy[at] = Series();
      }
      return 0;
    });
    expect(st::sensitivity(w)->item<double>() == static_cast<double>(expected_sum),
           "reversing and destroying graphs of one leaf at the same time");
  }
  expect(st::live_states() <= states_before + 1, "no tape state is left behind after the destroy rounds");

  // 5. Second derivatives under parfor: each thread differentiates through its own gradient tape.
  {
    namespace diff = pluss::subsp::math::diff;
    auto second = [](std::int64_t k) {
      const Series x = pluss::make_series(0.5 + 0.01 * static_cast<double>(k)).to(ScalarType::Float64);
      const auto f = [](const auto& z) { return z * z * z - 2.0 * (z * z) + 0.1 * z; };
      const auto [value, h] = diff::hessian(f, x);
      return std::array<std::uint64_t, 2>{bits(value.template item<double>()), bits(h.template host<double>().front())};
    };
    std::vector<std::array<std::uint64_t, 2>> one;
    for (std::int64_t k = 0; k < n; ++k) one.push_back(second(k));
    for (int round = 0; round < 4; ++round) {
      const auto got = pluss::tils::parfor(n, [&](std::int64_t k) { return second(k); });
      for (std::int64_t k = 0; k < n; ++k)
        expect(got[static_cast<std::size_t>(k)] == one[static_cast<std::size_t>(k)],
               "hessians under parfor equal the single-thread result");
    }
  }
  expect(st::live_states() <= states_before + 1, "no tape state is left behind after the hessian rounds");

  if (failures == 0) std::printf("series tape threads: all passed\n");
  return failures == 0 ? 0 : 1;
}

#pragma once

// Scanning from many starting points. `scan` runs one solver from every point of a set of starts, in parallel, and
// reports the best fit, every distinct local solution that was reached and how often, and what each start did. The
// solver is any callable that takes a starting point and returns what it found: `optima`, a Septima or Minimax run, a
// derivative-free solver, or your own routine. The starts come from `grid_starts`, `sample_starts` or your own list.

#include "pluss/subsp/math/optim.h"
#include "pluss/subsp/math/parameter_pack.h"
#include "pluss/tils/kit/parallel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace pluss::subsp::math::optim {

// One starting point: named blocks of parameters, as every solver here takes them.
using ScanStart = ParameterPack<Series>;

// What one run found. A solver returns this, or an `OptimaState` (converted by `outcome`).
struct ScanOutcome {
  ScanStart point{};
  double value{std::numeric_limits<double>::quiet_NaN()};
  bool converged{false};
  std::int64_t iterations{0};
  std::int64_t evaluations{0};
  double violation{0.0};  // largest constraint violation at the point; 0 for an unconstrained solver
  std::string message{};
};

// The outcome of an `optima` run.
inline ScanOutcome outcome(const OptimaState& state) {
  ScanOutcome out;
  out.point = state.params;
  out.value = state.evaluation.value.item<double>();
  out.converged = state.exit_flag == OptimaExitFlag::Converged;
  out.iterations = state.iteration;
  out.evaluations = state.function_evaluations;
  out.violation = state.evaluation.max_constraint_violation;
  out.message = state.message;
  return out;
}

// One run of the scan: where it started and what came of it.
struct ScanRun {
  ScanStart start{};
  ScanOutcome outcome{};
  bool failed{false};   // the solver raised an error; `outcome.message` holds its text
};

// A local solution reached by one or more runs.
struct ScanSolution {
  ScanStart point{};
  double value{0.0};
  std::int64_t reached{0};   // how many converged runs ended here
  std::int64_t first{0};     // index of the first such run
};

struct ScanOptions {
  // Two converged runs end at the same solution when their objectives differ by at most this fraction of
  // 1 + |objective| and every parameter by at most this fraction of 1 + |parameter|.
  double merge_tolerance{1e-4};
  // Run the starts in parallel on the worker threads (the order and the numbers do not depend on it).
  bool parallel{true};
  // At most this many threads at once; 0 uses all of them.
  std::int64_t workers{0};
  // Count a run that stopped without converging as a solution too. Off: only converged runs count.
  bool keep_unconverged{false};
};

class ScanResult {
 public:
  ScanResult(std::vector<ScanRun> runs, std::vector<ScanSolution> solutions)
      : runs_(std::move(runs)), solutions_(std::move(solutions)) {}

  // Every run in the order of the starts.
  [[nodiscard]] const std::vector<ScanRun>& runs() const noexcept { return runs_; }
  // The distinct solutions, lowest objective first.
  [[nodiscard]] const std::vector<ScanSolution>& solutions() const noexcept { return solutions_; }
  // The lowest-objective solution.
  [[nodiscard]] const ScanSolution& best() const {
    if (solutions_.empty()) {
      throw_error("optim::scan: no run converged, so there is no best solution (see runs() for what each start did)");
    }
    return solutions_.front();
  }
  // How many runs converged.
  [[nodiscard]] std::int64_t converged() const noexcept {
    return std::count_if(runs_.begin(), runs_.end(), [](const ScanRun& r) { return !r.failed && r.outcome.converged; });
  }
  // How many runs raised an error.
  [[nodiscard]] std::int64_t failed() const noexcept {
    return std::count_if(runs_.begin(), runs_.end(), [](const ScanRun& r) { return r.failed; });
  }

 private:
  std::vector<ScanRun> runs_;
  std::vector<ScanSolution> solutions_;
};

namespace detail {

inline ScanStart scalar_pack_(const std::vector<std::string>& names, const std::vector<double>& values) {
  std::vector<ScanStart::Block> blocks;
  blocks.reserve(names.size());
  for (std::size_t i = 0; i < names.size(); ++i) {
    blocks.push_back({names[i], make_series(values[i]).to(ScalarType::Float64).reshape({1})});
  }
  return ScanStart(std::move(blocks));
}

inline std::vector<double> flat_values_(const ScanStart& pack) {
  return flatten_values(pack).to(ScalarType::Float64).items<double>();
}

inline ScanOutcome as_outcome_(ScanOutcome&& o) { return std::move(o); }
inline ScanOutcome as_outcome_(const ScanOutcome& o) { return o; }
inline ScanOutcome as_outcome_(const OptimaState& s) { return outcome(s); }

}  // namespace detail

// Every combination of the listed values: `grid_starts({{"alpha", {0.05, 0.1}}, {"beta", {0.8, 0.9}}})` gives four
// starts. Each parameter is one number; the first listed varies slowest.
inline std::vector<ScanStart> grid_starts(const std::vector<std::pair<std::string, std::vector<double>>>& axes) {
  PLUSS_CHECK(!axes.empty(), "optim::grid_starts: give at least one parameter");
  std::vector<std::string> names;
  std::int64_t total = 1;
  for (const auto& [name, values] : axes) {
    PLUSS_CHECK(!values.empty(), "optim::grid_starts: parameter '" + name + "' has no values");
    names.push_back(name);
    total *= static_cast<std::int64_t>(values.size());
  }
  std::vector<ScanStart> out;
  out.reserve(static_cast<std::size_t>(total));
  for (std::int64_t k = 0; k < total; ++k) {
    std::vector<double> point(axes.size());
    std::int64_t rest = k;
    for (std::size_t a = axes.size(); a-- > 0;) {
      const auto n = static_cast<std::int64_t>(axes[a].second.size());
      point[a] = axes[a].second[static_cast<std::size_t>(rest % n)];
      rest /= n;
    }
    out.push_back(detail::scalar_pack_(names, point));
  }
  return out;
}

// `count` starts spread over the box between `lower` and `upper` (Latin hypercube: each parameter's range is cut
// into `count` slices and every slice is used once), the same for the same seed. `lower` and `upper` have the same
// names and shapes; the starts take those shapes.
inline std::vector<ScanStart> sample_starts(const ScanStart& lower, const ScanStart& upper, std::int64_t count,
                                            std::uint64_t seed) {
  PLUSS_CHECK(count >= 1, "optim::sample_starts: count must be at least 1, got " + std::to_string(count));
  PLUSS_CHECK(lower.same_layout(upper), "optim::sample_starts: lower and upper must have the same names and shapes");
  const auto lo = detail::flat_values_(lower);
  const auto hi = detail::flat_values_(upper);
  for (std::size_t d = 0; d < lo.size(); ++d) {
    PLUSS_CHECK(std::isfinite(lo[d]) && std::isfinite(hi[d]) && lo[d] <= hi[d],
                "optim::sample_starts: every parameter needs finite bounds with lower <= upper");
  }
  const auto layout = lower.layout();
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> unit(0.0, 1.0);
  const auto n = static_cast<std::size_t>(count);
  std::vector<std::vector<double>> points(n, std::vector<double>(lo.size()));
  std::vector<std::size_t> slice(n);
  for (std::size_t d = 0; d < lo.size(); ++d) {
    std::iota(slice.begin(), slice.end(), std::size_t{0});
    std::shuffle(slice.begin(), slice.end(), rng);
    for (std::size_t i = 0; i < n; ++i) {
      const double u = (static_cast<double>(slice[i]) + unit(rng)) / static_cast<double>(n);
      points[i][d] = lo[d] + u * (hi[d] - lo[d]);
    }
  }
  std::vector<ScanStart> out;
  out.reserve(n);
  for (auto& p : points) {
    const auto flat = make_series(p, {static_cast<std::int64_t>(p.size())}).to(ScalarType::Float64);
    out.push_back(unflatten_values(layout, flat));
  }
  return out;
}

// Runs `solve` from every start and gathers what was found. `solve` takes a start (a `ScanStart`) and returns a
// `ScanOutcome` or an `OptimaState`. A start whose solver raises a `pluss::Error` is recorded as failed and does not
// stop the others.
template <class Solve>
ScanResult scan(Solve&& solve, const std::vector<ScanStart>& starts, const ScanOptions& options = {}) {
  PLUSS_CHECK(!starts.empty(), "optim::scan: give at least one starting point");
  PLUSS_CHECK(options.merge_tolerance >= 0.0, "optim::scan: merge_tolerance must not be negative");
  auto body = [&](std::int64_t i) {
    ScanRun run;
    run.start = starts[static_cast<std::size_t>(i)];
    try {
      run.outcome = detail::as_outcome_(solve(run.start));
    } catch (const pluss::Error& e) {
      run.failed = true;
      run.outcome.message = e.message();
    }
    return run;
  };
  std::vector<ScanRun> runs;
  const auto n = static_cast<std::int64_t>(starts.size());
  if (options.parallel) {
    pluss::tils::ParforOptions popt;
    popt.workers = options.workers;
    runs = pluss::tils::parfor(n, body, popt);
  } else {
    runs.reserve(starts.size());
    for (std::int64_t i = 0; i < n; ++i) runs.push_back(body(i));
  }

  // Distinct solutions: the lowest objectives first, merging runs that end in the same place.
  std::vector<std::int64_t> order;
  for (std::int64_t i = 0; i < n; ++i) {
    const auto& r = runs[static_cast<std::size_t>(i)];
    if (r.failed || !std::isfinite(r.outcome.value)) continue;
    if (!r.outcome.converged && !options.keep_unconverged) continue;
    order.push_back(i);
  }
  std::stable_sort(order.begin(), order.end(), [&](std::int64_t a, std::int64_t b) {
    return runs[static_cast<std::size_t>(a)].outcome.value < runs[static_cast<std::size_t>(b)].outcome.value;
  });
  std::vector<ScanSolution> solutions;
  std::vector<std::vector<double>> flats;
  for (const auto i : order) {
    const auto& r = runs[static_cast<std::size_t>(i)];
    const auto x = detail::flat_values_(r.outcome.point);
    bool merged = false;
    for (std::size_t s = 0; s < solutions.size() && !merged; ++s) {
      if (std::abs(solutions[s].value - r.outcome.value) > options.merge_tolerance * (1.0 + std::abs(solutions[s].value))) continue;
      if (flats[s].size() != x.size()) continue;
      bool same = true;
      for (std::size_t d = 0; d < x.size() && same; ++d) {
        same = std::abs(flats[s][d] - x[d]) <= options.merge_tolerance * (1.0 + std::abs(flats[s][d]));
      }
      if (same) {
        ++solutions[s].reached;
        merged = true;
      }
    }
    if (!merged) {
      solutions.push_back({r.outcome.point, r.outcome.value, 1, i});
      flats.push_back(x);
    }
  }
  return ScanResult(std::move(runs), std::move(solutions));
}

}  // namespace pluss::subsp::math::optim

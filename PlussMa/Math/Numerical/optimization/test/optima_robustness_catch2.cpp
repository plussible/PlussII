#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <pluss/ma.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>


namespace {

using Catch::Approx;
using pluss::ScalarType;
using pluss::Series;
using pluss::subsp::math::optim::ConstrainedProblem;
using pluss::subsp::math::optim::EvalStatus;
using pluss::subsp::math::optim::OptimaAlgorithm;
using pluss::subsp::math::optim::OptimaExitFlag;
using pluss::subsp::math::optim::OptimaOptions;
using pluss::subsp::math::optim::ParameterPack;
using pluss::subsp::math::optim::optima;

double as_f64_scalar(const Series& x) {
  return x.to(pluss::pCPU, ScalarType::Float64).item<double>();
}

Series scalar(double value) {
  return pluss::make_series(value).to(ScalarType::Float64).reshape({1});
}

ConstrainedProblem make_structured_working_set_problem(std::int64_t n,
                                                       const Series& target,
                                                       double difference_cap) {
  ConstrainedProblem problem;
  problem.objective.autodiff = [target](const ParameterPack<Series>& p) -> Series {
    const Series x = p.at("x");
    const Series diff = x - target;
    return diff.square().sum();
  };

  std::vector<double> aeq(static_cast<std::size_t>(n), 1.0);
  std::vector<double> target_vec = target.to(pluss::pCPU, ScalarType::Float64).host<double>();
  double sum_target = 0.0;
  for (double t : target_vec) sum_target += t;
  problem.linear.Aeq = pluss::make_series(aeq, {1, n}).to(ScalarType::Float64);
  problem.linear.beq = pluss::make_series(std::vector<double>{sum_target}, {1}).to(ScalarType::Float64);

  std::vector<double> aineq(static_cast<std::size_t>(2 * (n - 1) * n), 0.0);
  std::vector<double> bineq(static_cast<std::size_t>(2 * (n - 1)), difference_cap);
  for (std::int64_t i = 0; i < n - 1; ++i) {
    const std::int64_t row0 = 2 * i;
    const std::int64_t row1 = row0 + 1;
    aineq[static_cast<std::size_t>(row0 * n + i)] = 1.0;
    aineq[static_cast<std::size_t>(row0 * n + i + 1)] = -1.0;
    aineq[static_cast<std::size_t>(row1 * n + i)] = -1.0;
    aineq[static_cast<std::size_t>(row1 * n + i + 1)] = 1.0;
  }
  problem.linear.Aineq = pluss::make_series(aineq, {2 * (n - 1), n}).to(ScalarType::Float64);
  problem.linear.bineq = pluss::make_series(bineq, {2 * (n - 1)}).to(ScalarType::Float64);
  problem.bounds.lower = pluss::subsp::math::optim::pack_series(pluss::series::zeros({n}, pluss::Config{}.with_dtype(ScalarType::Float64)));
  problem.bounds.upper = pluss::subsp::math::optim::pack_series(pluss::series::ones({n}, pluss::Config{}.with_dtype(ScalarType::Float64)));
  return problem;
}

} // namespace

TEST_CASE("Merit method converges on a bounded Rosenbrock scaled by a million", "[optima][merit][regression]") {
  // The quasi-Newton model starts as the identity: without rescaling it to the curvature seen along the first step, and
  // without a short first step after a reset, a badly scaled objective spent the whole iteration budget in line searches.
  for (const double k : {1e2, 1e6}) {
    ConstrainedProblem problem;
    problem.objective.autodiff = [k](const ParameterPack<Series>& p) -> Series {
      const Series x = p.at("x1");
      const Series y = p.at("x2");
      return ((y - x.square()).square() * 100.0 + (1.0 - x).square()) * k;
    };
    problem.bounds.lower = ParameterPack<Series>({{"x1", scalar(-2.0)}, {"x2", scalar(-2.0)}});
    problem.bounds.upper = ParameterPack<Series>({{"x1", scalar(2.0)}, {"x2", scalar(2.0)}});
    OptimaOptions options;
    options.algorithm = OptimaAlgorithm::MeritMethod;
    const auto result = optima(problem, ParameterPack<Series>({{"x1", scalar(-1.2)}, {"x2", scalar(1.0)}}), options);
    CHECK(result.exit_flag == OptimaExitFlag::Converged);
    CHECK(as_f64_scalar(result.params.at("x1").reshape({})) == Approx(1.0).margin(1e-5));
    CHECK(as_f64_scalar(result.params.at("x2").reshape({})) == Approx(1.0).margin(1e-5));
    CHECK(result.iteration < 200);
  }
}

TEST_CASE("Curved equality constraints do not force tiny steps (second-order correction)", "[optima][soc][regression]") {
  // A step along the linearised constraint leaves a curved constraint by an amount that grows with the square of the
  // step. A second-order correction brings the trial point back, so the full step can be accepted instead of being cut
  // until it is useless (the Maratos effect). hs_26 and hs_6 are the standard cases.
  {
    ConstrainedProblem problem;  // hs_26: minimise (x1-x2)^2 + (x2-x3)^4 on x1 (1 + x2^2) + x3^4 = 3
    problem.objective.autodiff = [](const ParameterPack<Series>& p) -> Series {
      return (p.at("x1") - p.at("x2")).square() + (p.at("x2") - p.at("x3")).pow(4.0);
    };
    problem.nonlinear.equality = [](const ParameterPack<Series>& p) -> Series {
      return p.at("x1") * (1.0 + p.at("x2").square()) + p.at("x3").pow(4.0) - 3.0;
    };
    OptimaOptions options;
    options.algorithm = OptimaAlgorithm::InternalProtocol;
    const auto result = optima(problem, ParameterPack<Series>({{"x1", scalar(-2.6)}, {"x2", scalar(2.0)}, {"x3", scalar(2.0)}}), options);
    CHECK(result.exit_flag == OptimaExitFlag::Converged);
    CHECK(result.evaluation.max_constraint_violation <= 1e-6);
    CHECK(result.evaluation.value.item<double>() < 1e-5);
    CHECK(result.iteration < 100);
  }
  {
    ConstrainedProblem problem;  // hs_6: minimise (1-x1)^2 on 10 (x2 - x1^2) = 0
    problem.objective.autodiff = [](const ParameterPack<Series>& p) -> Series { return (1.0 - p.at("x1")).square(); };
    problem.nonlinear.equality = [](const ParameterPack<Series>& p) -> Series { return 10.0 * (p.at("x2") - p.at("x1").square()); };
    OptimaOptions options;
    options.algorithm = OptimaAlgorithm::WorkingSet;
    const auto result = optima(problem, ParameterPack<Series>({{"x1", scalar(-1.2)}, {"x2", scalar(1.0)}}), options);
    CHECK(result.exit_flag == OptimaExitFlag::Converged);
    CHECK(result.evaluation.max_constraint_violation <= 1e-6);
    CHECK(result.evaluation.value.item<double>() < 1e-8);
    CHECK(result.function_evaluations < 600);
  }
}

TEST_CASE("Working set stops at a feasible optimum instead of repeating restoration steps", "[optima][working_set][regression]") {
  // A GARCH(1,1) likelihood has a feasible interior optimum with bounds and one linear row. Once the iterate is
  // there, no step improves the objective by more than rounding; restoration has no violation to repair and must not
  // be counted as progress, otherwise the run repeats zero-length steps until the iteration budget is spent.
  constexpr std::int64_t n = 200;
  for (const double seed : {12.9898, 78.233, 4.1414, 39.346, 0.7071, 91.1234}) {
  std::vector<double> r(static_cast<std::size_t>(n));
  double variance = 0.2;
  for (std::int64_t t = 0; t < n; ++t) {
    const double z = std::sin(seed * static_cast<double>(t + 1)) * 2.2;
    r[static_cast<std::size_t>(t)] = std::sqrt(variance) * z;
    variance = 0.05 + 0.12 * r[static_cast<std::size_t>(t)] * r[static_cast<std::size_t>(t)] + 0.8 * variance;
  }
  ConstrainedProblem problem;
  problem.objective.autodiff = [r](const ParameterPack<Series>& p) -> Series {
    const Series omega = p.at("omega"), alpha = p.at("alpha"), beta = p.at("beta");
    Series var = omega / (1.0 - alpha - beta).clamp(1e-8, 1e30);
    Series nll = pluss::series::make({0.0});
    for (std::size_t t = 0; t < r.size(); ++t) {
      if (t > 0) var = omega + alpha * pluss::series::make({r[t - 1] * r[t - 1]}) + beta * var;
      const Series vc = var.clamp(1e-12, 1e12);
      nll = nll + 0.5 * (vc.log() + pluss::series::make({r[t] * r[t]}) / vc);
    }
    return nll.sum();
  };
  problem.bounds.lower = ParameterPack<Series>({{"omega", scalar(1e-8)}, {"alpha", scalar(0.0)}, {"beta", scalar(0.0)}});
  problem.bounds.upper = ParameterPack<Series>({{"omega", scalar(1e30)}, {"alpha", scalar(1.0)}, {"beta", scalar(1.0)}});
  problem.linear.Aineq = pluss::series::make({{0.0, 1.0, 1.0}});
  problem.linear.bineq = pluss::series::make({0.999});
  OptimaOptions options;
  options.algorithm = OptimaAlgorithm::WorkingSet;
  options.working_set.optimality_tolerance = 1e-6;
  options.working_set.constraint_tolerance = 1e-8;
  const auto result = optima(problem, ParameterPack<Series>({{"omega", scalar(0.01)}, {"alpha", scalar(0.15)}, {"beta", scalar(0.7)}}), options);
  CHECK(result.evaluation.max_constraint_violation <= 1e-8);
  INFO("seed " << seed);
  CHECK(result.exit_flag == OptimaExitFlag::Converged);
  CHECK(result.iteration < 40);
  }
}

TEST_CASE("A likelihood with jumps ends as a local minimum, not as a failure, in every algorithm", "[optima][regression]") {
  // A bootstrap particle filter for a stochastic-volatility model: the resampling picks particles by index, so the
  // likelihood is piecewise continuous and, near its minimum, every step that follows the pathwise gradient crosses a
  // jump and raises the value. At a feasible point that is a local minimum to within the resolution of the objective,
  // and each algorithm reports it as converged instead of as a failed line search.
  constexpr std::int64_t T = 150, N = 200;
  constexpr double pi = 3.14159265358979323846;
  std::mt19937_64 engine(20261221ULL);
  const auto uniform = [&]() { return (static_cast<double>(engine() >> 11) + 0.5) / 9007199254740992.0; };
  const auto normal = [&]() { return std::sqrt(-2.0 * std::log(uniform())) * std::cos(2.0 * pi * uniform()); };
  std::vector<double> returns(static_cast<std::size_t>(T)), draws(static_cast<std::size_t>(T * N)), offsets(static_cast<std::size_t>(T));
  double state = -1.0 + 0.25 / std::sqrt(1.0 - 0.95 * 0.95) * normal();
  for (std::int64_t t = 0; t < T; ++t) {
    state = -1.0 + 0.95 * (state + 1.0) + 0.25 * normal();
    returns[static_cast<std::size_t>(t)] = std::exp(0.5 * state) * normal();
  }
  for (auto& v : draws) v = normal();
  for (auto& v : offsets) v = uniform();
  std::vector<Series> draw_rows;
  for (std::int64_t t = 0; t < T; ++t) {
    draw_rows.push_back(pluss::make_series(std::vector<double>(draws.begin() + t * N, draws.begin() + (t + 1) * N), {N}).to(ScalarType::Float64));
  }
  const Series draws0 = draw_rows.front();

  for (const auto algorithm : {OptimaAlgorithm::SequentialQP, OptimaAlgorithm::InternalProtocol, OptimaAlgorithm::MeritMethod,
                               OptimaAlgorithm::WorkingSet}) {
    ConstrainedProblem problem;
    problem.objective.autodiff = [&](const ParameterPack<Series>& p) -> Series {
      const Series mu = p.at("mu"), phi = p.at("phi"), sigma = p.at("sigma");
      Series h = mu + sigma / (1.0 - phi * phi).sqrt() * draws0;
      Series loglik = pluss::series::make({0.0}).to(ScalarType::Float64);
      for (std::int64_t t = 0; t < T; ++t) {
        const double r = returns[static_cast<std::size_t>(t)];
        h = mu + phi * (h - mu) + sigma * draw_rows[static_cast<std::size_t>(t)];
        const Series w = (h * -0.5 - (h * -1.0).exp() * (0.5 * r * r)).exp() * (1.0 / std::sqrt(2.0 * pi));
        loglik = loglik + (w.sum() / static_cast<double>(N)).clamp(1e-300, 1e300).log();
        const auto weights = w.host<double>();
        double total = 0.0;
        for (double x : weights) total += x;
        std::vector<std::int64_t> pick(static_cast<std::size_t>(N));
        double cumulative = weights[0] / total;
        std::int64_t j = 0;
        for (std::int64_t i = 0; i < N; ++i) {
          const double target = offsets[static_cast<std::size_t>(t)] / static_cast<double>(N) + static_cast<double>(i) / static_cast<double>(N);
          while (target > cumulative && j < N - 1) { ++j; cumulative += weights[static_cast<std::size_t>(j)] / total; }
          pick[static_cast<std::size_t>(i)] = j;
        }
        h = h.index_select(0, pluss::make_series(pick, {N}).to(ScalarType::Int64));
      }
      return (loglik * -1.0).sum();
    };
    problem.bounds.lower = ParameterPack<Series>({{"mu", scalar(-10.0)}, {"phi", scalar(-0.99)}, {"sigma", scalar(0.01)}});
    problem.bounds.upper = ParameterPack<Series>({{"mu", scalar(10.0)}, {"phi", scalar(0.995)}, {"sigma", scalar(2.0)}});
    OptimaOptions options;
    options.algorithm = algorithm;
    options.sequential_qp.max_iterations = 200;
    options.internal_protocol.max_iterations = 200;
    options.working_set.max_iterations = 200;
    const auto result = optima(problem, ParameterPack<Series>({{"mu", scalar(0.0)}, {"phi", scalar(0.5)}, {"sigma", scalar(0.5)}}), options);
    INFO("algorithm " << static_cast<int>(algorithm) << " message: " << result.message);
    CHECK(result.exit_flag == OptimaExitFlag::Converged);
    CHECK(result.evaluation.max_constraint_violation <= 1e-8);
  }
}

TEST_CASE("Optima working set remains robust on structured active-constraint families", "[optima][working_set][stress]") {
  constexpr std::int64_t n = 24;
  const Series target =
      pluss::series::linspace(0.18, 0.72, n, pluss::Config{}.with_dtype(ScalarType::Float64)).reshape({n});

  std::vector<double> initial_values(static_cast<std::size_t>(n), 0.0);
  for (std::int64_t i = 0; i < n; ++i) {
    initial_values[static_cast<std::size_t>(i)] = (i % 2 == 0) ? 0.95 : 0.05;
  }
  const Series initial = pluss::make_series(initial_values, {n}).to(ScalarType::Float64);

  const ConstrainedProblem problem = make_structured_working_set_problem(n, target, 0.16);

  OptimaOptions sqp = pluss::subsp::math::optim::presets::sequential_qp();
  sqp.algorithm = OptimaAlgorithm::SequentialQP;
  sqp.sequential_qp.max_iterations = 220;
  sqp.sequential_qp.constraint_tolerance = 1e-8;
  sqp.sequential_qp.optimality_tolerance = 1e-6;

  OptimaOptions ws = sqp;
  ws.algorithm = OptimaAlgorithm::WorkingSet;
  ws.working_set.max_iterations = 220;
  ws.working_set.max_working_set_violations = 6;
  ws.working_set.add_constraint_tolerance = 5e-4;
  ws.working_set.multiplier_smoothing = 0.7;

  const auto sqp_result = optima(problem, initial, sqp);
  const auto ws_result = optima(problem, initial, ws);

  INFO("sqp_exit=" << static_cast<int>(sqp_result.exit_flag)
                   << " ws_exit=" << static_cast<int>(ws_result.exit_flag)
                   << " sqp_viol=" << sqp_result.evaluation.max_constraint_violation
                   << " ws_viol=" << ws_result.evaluation.max_constraint_violation
                   << " sqp_obj=" << as_f64_scalar(sqp_result.evaluation.value)
                   << " ws_obj=" << as_f64_scalar(ws_result.evaluation.value));

  REQUIRE(ws_result.evaluation.status == EvalStatus::Ok);
  REQUIRE(std::isfinite(as_f64_scalar(ws_result.evaluation.value)));
  REQUIRE(ws_result.evaluation.max_constraint_violation <= 1e-6);
  // The target lies inside every constraint, so the exact optimum has no active constraint.
  REQUIRE(as_f64_scalar(ws_result.evaluation.value) <= 1e-10);
  REQUIRE(ws_result.evaluation.max_constraint_violation <= sqp_result.evaluation.max_constraint_violation + 1e-6);
  REQUIRE(as_f64_scalar(ws_result.evaluation.value) <= as_f64_scalar(sqp_result.evaluation.value) + 1e-5);
}

TEST_CASE("Internal protocol feasibility mode recovers from infeasible starts", "[optima][internal_protocol][feasibility]") {
  ConstrainedProblem problem;
  problem.objective.autodiff = [](const ParameterPack<Series>& p) -> Series {
    const Series x = p.at("x");
    const Series center = (pluss::make_series(std::vector<double>{0.2, 0.2}, {2}).to(ScalarType::Float64));
    return (x - center).square().sum();
  };
  problem.nonlinear.inequality = [](const ParameterPack<Series>& p) -> Series {
    const Series x = p.at("x");
    const Series total = x.sum();
    return 1.2 - total;
  };
  problem.bounds.lower = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{0.0, 0.0}, {2}).to(ScalarType::Float64));
  problem.bounds.upper = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{1.0, 1.0}, {2}).to(ScalarType::Float64));

  const Series initial = pluss::make_series(std::vector<double>{0.1, 0.1}, {2}).to(ScalarType::Float64);
  OptimaOptions options = pluss::subsp::math::optim::presets::internal_protocol();
  options.internal_protocol.max_iterations = 160;
  options.internal_protocol.enable_feasibility_phase = true;
  options.internal_protocol.constraint_tolerance = 1e-8;
  options.internal_protocol.optimality_tolerance = 1e-6;

  const auto result = optima(problem, initial, options);
  const Series x = result.params.at("x").reshape({2});
  const double sum_x = as_f64_scalar(x.sum());

  INFO("exit=" << static_cast<int>(result.exit_flag)
               << " violation=" << result.evaluation.max_constraint_violation
               << " sum_x=" << sum_x
               << " detail=" << result.output.detail_message);

  REQUIRE(result.evaluation.status == EvalStatus::Ok);
  REQUIRE(result.evaluation.max_constraint_violation <= 1e-6);
  REQUIRE(sum_x >= Approx(1.2).margin(1e-5));
  REQUIRE(result.exit_flag != OptimaExitFlag::InvalidProblem);
  REQUIRE(result.exit_flag != OptimaExitFlag::NonFiniteEvaluation);
}

TEST_CASE("Internal protocol remains numerically stable on ill-conditioned scaled constraints", "[optima][internal_protocol][numerical_stability]") {
  ConstrainedProblem problem;
  const Series weights = pluss::make_series(std::vector<double>{1e6, 1e-6}, {2}).to(ScalarType::Float64);
  problem.objective.autodiff = [weights](const ParameterPack<Series>& p) -> Series {
    const Series x = p.at("x");
    return (weights * x.square()).sum();
  };
  problem.linear.Aeq = pluss::make_series(std::vector<double>{1.0, 1.0}, {1, 2}).to(ScalarType::Float64);
  problem.linear.beq = pluss::make_series(std::vector<double>{1.0}, {1}).to(ScalarType::Float64);
  problem.bounds.lower = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{-2.0, -2.0}, {2}).to(ScalarType::Float64));
  problem.bounds.upper = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{2.0, 2.0}, {2}).to(ScalarType::Float64));

  const Series initial = pluss::make_series(std::vector<double>{0.8, 0.2}, {2}).to(ScalarType::Float64);
  OptimaOptions options = pluss::subsp::math::optim::presets::internal_protocol();
  options.internal_protocol.max_iterations = 200;
  options.internal_protocol.constraint_tolerance = 1e-10;
  options.internal_protocol.optimality_tolerance = 1e-8;
  options.internal_protocol.problem_scaling = pluss::subsp::math::optim::OptimaProblemScaling::ObjectiveAndConstraints;

  const auto result = optima(problem, initial, options);
  const Series x = result.params.at("x").reshape({2});
  const double x0 = as_f64_scalar(x.select(0, 0));
  const double x1 = as_f64_scalar(x.select(0, 1));

  INFO("exit=" << static_cast<int>(result.exit_flag)
               << " objective=" << as_f64_scalar(result.evaluation.value)
               << " violation=" << result.evaluation.max_constraint_violation
               << " first_order=" << result.output.first_order_optimality
               << " x0=" << x0
               << " x1=" << x1);

  REQUIRE(result.evaluation.status == EvalStatus::Ok);
  REQUIRE(std::isfinite(as_f64_scalar(result.evaluation.value)));
  REQUIRE(result.evaluation.max_constraint_violation <= 1e-8);
  REQUIRE(std::isfinite(result.output.first_order_optimality));
  REQUIRE(std::abs(x0) <= 1e-2);
  REQUIRE(x1 == Approx(1.0).margin(1e-2));
}

TEST_CASE("Internal protocol does not enter feasibility mode when already feasible", "[optima][internal_protocol][regression]") {
  ConstrainedProblem problem;
  problem.objective.autodiff = [](const ParameterPack<Series>& p) -> Series {
    const Series x = p.at("x");
    return x.square().sum();
  };
  problem.bounds.lower = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{-1.0, -1.0}, {2}).to(ScalarType::Float64));
  problem.bounds.upper = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{1.0, 1.0}, {2}).to(ScalarType::Float64));

  const Series initial = pluss::make_series(std::vector<double>{0.2, -0.3}, {2}).to(ScalarType::Float64);
  OptimaOptions options = pluss::subsp::math::optim::presets::internal_protocol();
  options.internal_protocol.max_iterations = 20;
  options.internal_protocol.max_line_search_iterations = 0; // force no accepted LS step
  options.internal_protocol.enable_restoration = false;     // force direct fallback path
  options.internal_protocol.enable_feasibility_phase = true;
  options.internal_protocol.constraint_tolerance = 1e-8;

  const auto result = optima(problem, initial, options);
  const bool mentions_feasibility =
      result.message.find("feasibility phase") != std::string::npos ||
      result.output.detail_message.find("feasibility phase") != std::string::npos;

  INFO("exit=" << static_cast<int>(result.exit_flag)
               << " violation=" << result.evaluation.max_constraint_violation
               << " message=" << result.message
               << " detail=" << result.output.detail_message);

  REQUIRE(result.evaluation.status == EvalStatus::Ok);
  REQUIRE(result.evaluation.max_constraint_violation <= options.internal_protocol.constraint_tolerance);
  REQUIRE_FALSE(mentions_feasibility);
}

TEST_CASE("Optima autodiff stays connected through staged copy_ objectives", "[optima][autodiff][inplace]") {
  ConstrainedProblem problem;
  const Series target = pluss::make_series(std::vector<double>{0.4, -0.6, 0.8}, {3}).to(ScalarType::Float64);
  problem.objective.autodiff = [target](const ParameterPack<Series>& p) -> Series {
    const Series x = p.at("x");
    const Series xv = x;
    Series staged = pluss::series::zeros_like(xv);
    for (std::int64_t i = 0; i < xv.size(0); ++i) {
      staged.select(0, i).copy_(xv.select(0, i));
    }
    const Series diff = staged - target;
    return diff.square().sum();
  };
  problem.bounds.lower = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{-2.0, -2.0, -2.0}, {3}).to(ScalarType::Float64));
  problem.bounds.upper = pluss::subsp::math::optim::pack_series(pluss::make_series(std::vector<double>{2.0, 2.0, 2.0}, {3}).to(ScalarType::Float64));

  const Series initial = pluss::make_series(std::vector<double>{1.4, -1.2, 1.1}, {3}).to(ScalarType::Float64);
  OptimaOptions options = pluss::subsp::math::optim::presets::internal_protocol();
  options.internal_protocol.max_iterations = 80;
  options.internal_protocol.constraint_tolerance = 1e-8;
  options.internal_protocol.optimality_tolerance = 1e-6;

  const auto result = optima(problem, initial, options);

  INFO("exit=" << static_cast<int>(result.exit_flag)
               << " status=" << static_cast<int>(result.evaluation.status)
               << " objective=" << as_f64_scalar(result.evaluation.value)
               << " first_order=" << result.output.first_order_optimality
               << " detail=" << result.output.detail_message);

  REQUIRE(result.evaluation.status == EvalStatus::Ok);
  REQUIRE(std::isfinite(as_f64_scalar(result.evaluation.value)));
  REQUIRE(std::isfinite(result.output.first_order_optimality));
}

TEST_CASE("analytic nonlinear callbacks may leave an unused residual kind undefined", "[optima][analytic]") {
  // minimize x^2 + y^2 subject to 4 - x*y <= 0; the callback defines only the inequality.
  const auto scalar = [](double v) { return pluss::make_series(v).to(ScalarType::Float64); };
  const auto pair = [&](double x, double y) { return pluss::subsp::math::optim::pack_scalars({{"x", scalar(x)}, {"y", scalar(y)}}); };
  const auto block = [&](double v) { return pluss::make_series(std::vector<double>{v}, {1, 1}).to(ScalarType::Float64); };

  for (const auto algorithm :
       {OptimaAlgorithm::SequentialQP, OptimaAlgorithm::WorkingSet, OptimaAlgorithm::InternalProtocol}) {
    ConstrainedProblem problem;
    problem.objective.autodiff = [](const ParameterPack<Series>& p) -> Series {
      return p.at("x").square() + p.at("y").square();
    };
    problem.nonlinear.analytic = [&](const ParameterPack<Series>& p) {
      const double x = as_f64(p.at("x")), y = as_f64(p.at("y"));
      pluss::subsp::math::optim::NonlinearConstraintEvaluation e;
      e.inequality = pluss::make_series(std::vector<double>{4.0 - x * y}, {1}).to(ScalarType::Float64);
      e.inequality_jacobian = ParameterPack<Series>(std::vector<ParameterPack<Series>::Block>{{"x", block(-y)}, {"y", block(-x)}});
      return e;
    };
    problem.bounds.lower = pair(0.1, 0.1);
    problem.bounds.upper = pair(10, 10);
    OptimaOptions options;
    options.algorithm = algorithm;
    const auto result = optima(problem, pair(1, 3), options);
    REQUIRE(result.exit_flag == OptimaExitFlag::Converged);
    REQUIRE(as_f64(result.params.at("x")) == Approx(2.0).margin(1e-4));
    REQUIRE(as_f64(result.params.at("y")) == Approx(2.0).margin(1e-4));
  }
}

TEST_CASE("the elastic QP solver recovers when its default start stalls", "[optima][qp]") {
  // A step with two boxed variables whose bounds are far from the iterate: the minimizer of the model is the interior
  // point d = -g (curvature 1), every bound is slack and every elastic variable is zero. With the default start the
  // interior iteration cycled for penalty weights between 100 and 10^6 and returned a wrong step.
  using pluss::subsp::math::optim::detail::QpLinearSolverSettings;
  using pluss::subsp::math::optim::detail::solve_elastic_qp_;
  const std::vector<double> B = {1, 0, 0, 1}, g = {-11.39554, -0.61824};
  const std::vector<double> Ai = {-1, 0, 0, -1, 1, 0, 0, 1}, c = {-0.9, -49.0, -19.0, -950.0}, Ae, h;
  for (const double rho : {10.0, 100.0, 1e3, 1e4, 1e5, 1e6}) {
    const auto result = solve_elastic_qp_(B, g, Ae, h, Ai, c, rho, QpLinearSolverSettings{});
    INFO("rho = " << rho);
    REQUIRE(result.ok);
    REQUIRE(result.d[0] == Approx(11.39554).margin(1e-6));
    REQUIRE(result.d[1] == Approx(0.61824).margin(1e-6));
    REQUIRE(result.elastic_max < 1e-7);
  }
}

TEST_CASE("Optima exit flags have readable names", "[optima][names]") {
  using pluss::subsp::math::optim::optima_exit_flag_name;
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::Converged) == "Converged");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::MaxIterations) == "MaxIterations");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::Stopped) == "Stopped");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::NoFeasiblePoint) == "NoFeasiblePoint");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::ObjectiveTargetReached) == "ObjectiveTargetReached");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::NonFiniteEvaluation) == "NonFiniteEvaluation");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::InvalidProblem) == "InvalidProblem");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::NoProgress) == "NoProgress");
  REQUIRE(optima_exit_flag_name(OptimaExitFlag::ConstraintStationary) == "ConstraintStationary");
}

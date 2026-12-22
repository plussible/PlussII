#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <pluss/ma.h>

#include <cmath>
#include <cstdint>
#include <vector>

namespace {

namespace optim = pluss::subsp::math::optim;
using Catch::Approx;
using Pack = optim::ParameterPack<pluss::Series>;

// Four minima, all with objective 0.
optim::ConstrainedProblem himmelblau() {
  optim::ConstrainedProblem p;
  p.objective.autodiff = [](const Pack& q) {
    auto x = q.at("x");
    auto y = q.at("y");
    return (x * x + y - 11.0).square() + (x + y * y - 7.0).square();
  };
  return p;
}

}  // namespace

TEST_CASE("scan over a grid finds all four minima of a multimodal objective", "[optima][scan]") {
  const auto problem = himmelblau();
  const auto starts = optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}});
  REQUIRE(starts.size() == 16);
  optim::OptimaOptions options;
  const auto found = optim::scan([&](const Pack& x0) { return optim::optima(problem, x0, options); }, starts);
  REQUIRE(found.runs().size() == 16);
  REQUIRE(found.failed() == 0);
  REQUIRE(found.solutions().size() == 4);
  REQUIRE(found.best().value == Approx(0.0).margin(1e-8));
  std::int64_t reached = 0;
  for (const auto& s : found.solutions()) {
    reached += s.reached;
    REQUIRE(s.value == Approx(0.0).margin(1e-6));
  }
  REQUIRE(reached == found.converged());
}

TEST_CASE("scan gives the same answer in parallel and in order", "[optima][scan]") {
  const auto problem = himmelblau();
  Pack lo({{"x", pluss::make_series(-5.0).to(pluss::ScalarType::Float64).reshape({1})},
           {"y", pluss::make_series(-5.0).to(pluss::ScalarType::Float64).reshape({1})}});
  Pack hi({{"x", pluss::make_series(5.0).to(pluss::ScalarType::Float64).reshape({1})},
           {"y", pluss::make_series(5.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const auto starts = optim::sample_starts(lo, hi, 24, 7);
  REQUIRE(starts.size() == 24);
  REQUIRE(optim::sample_starts(lo, hi, 24, 7).front().at("x").items<double>()[0] == starts.front().at("x").items<double>()[0]);
  optim::OptimaOptions options;
  auto solve = [&](const Pack& x0) { return optim::optima(problem, x0, options); };
  optim::ScanOptions serial;
  serial.parallel = false;
  const auto a = optim::scan(solve, starts);
  const auto b = optim::scan(solve, starts, serial);
  REQUIRE(a.solutions().size() == b.solutions().size());
  for (std::size_t i = 0; i < a.runs().size(); ++i) {
    REQUIRE(a.runs()[i].outcome.value == b.runs()[i].outcome.value);
    REQUIRE(a.runs()[i].outcome.iterations == b.runs()[i].outcome.iterations);
  }
}

TEST_CASE("a start whose solver raises an error is recorded and does not stop the scan", "[optima][scan]") {
  const auto starts = optim::grid_starts({{"x", {1.0, 2.0, 3.0}}});
  const auto found = optim::scan(
      [](const Pack& x0) -> optim::ScanOutcome {
        const double v = x0.at("x").items<double>()[0];
        if (v == 2.0) pluss::throw_error("no good");
        optim::ScanOutcome out;
        out.point = x0;
        out.value = v;
        out.converged = true;
        return out;
      },
      starts);
  REQUIRE(found.failed() == 1);
  REQUIRE(found.runs()[1].failed);
  REQUIRE(found.runs()[1].outcome.message == "no good");
  REQUIRE(found.solutions().size() == 2);
  REQUIRE(found.best().value == Approx(1.0));
}

TEST_CASE("scan reports when nothing converged", "[optima][scan]") {
  const auto starts = optim::grid_starts({{"x", {1.0, 2.0}}});
  const auto found = optim::scan([](const Pack& x0) { optim::ScanOutcome o; o.point = x0; o.value = 1.0; return o; }, starts);
  REQUIRE(found.solutions().empty());
  REQUIRE_THROWS_AS(found.best(), pluss::Error);
}

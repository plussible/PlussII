#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const std::int64_t n = 32;
  const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto axis = [&](std::int64_t k) {
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(k)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(two_pi / n).reshape(view).expand(grid.shape(), true);
  };
  const auto x = axis(0), y = axis(1);
  const auto u = x.cos().neg().mul(y.sin()).unsqueeze(0).unite(std::vector<pluss::Series>{x.sin().mul(y.cos()).unsqueeze(0)}, 0);
  const auto begin = fluids::make_state(SeriesQuantity<common::Speed>::from_si(u), SeriesQuantity<common::Pressure>::from_si(u.select(0, 0).mul(0.0)), grid);
  // run to 1 s in a given number of steps
  const auto run = [&](fluids::StepRule rule, int steps) {
    fluids::StepOptions options;
    options.rule = rule;
    auto st = begin;
    long evaluations = 0;
    for (int k = 0; k < steps; ++k) {
      const auto r = fluids::advance(st, grid, density, viscosity, seconds(k / static_cast<double>(steps)), seconds(1.0 / steps), options);
      st = r.state;
      evaluations += r.rate_evaluations;
    }
    return std::make_pair(st.velocity().si_value(), evaluations);
  };
  // the reference: the third-order rule with 20 times as many steps, on the same grid, so that only the error in time remains
  const auto reference = run(fluids::StepRule::Rk3, 500).first;
  out.print_defaults(PrintOptions{}.sci(3));
  const std::vector<std::pair<const char *, fluids::StepRule>> rules = {{"Euler", fluids::StepRule::Euler}, {"Rk2", fluids::StepRule::Rk2}, {"Rk3", fluids::StepRule::Rk3}, {"Imex1", fluids::StepRule::Imex1}};
  for (const auto &[name, rule] : rules)
    for (const int steps : {25, 50}) {
      const auto [v, evaluations] = run(rule, steps);
      out.writeln(name, " steps =", steps, " evaluations =", evaluations, " difference from the reference =", flat(v.sub(reference).abs().amax())[0]);
    }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <exception>

using namespace pluss::tils;
namespace mechanics = pluss::ma::natsci::physics::mechanics;
namespace common = pluss::ma::natsci::common;

using Coordinate = common::Length;
using Momentum = mechanics::CanonicalMomentum<Coordinate>;
using Velocity = mechanics::CoordinateRate<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }  // one coordinate per state

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const auto potential = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(q.si_value().cos().neg().add(1.0).sum(-1, false));
  };
  const auto kinetic = [](const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).sum(-1, false));
  };
  // run forward 100 steps, then flip the sign of the step and run 100 steps back: the leapfrog rule is time-reversible
  const auto start = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({1.2})), common::SeriesQuantity<Momentum>::from_si(col({0.3})));
  auto state = start;
  double t = 0.0;
  for (int k = 0; k < 100; ++k) { state = mechanics::symplectic_step(state, common::ScalarQuantity<common::Time>::from_si(0.05), potential, kinetic, common::ScalarQuantity<common::Time>::from_si(t)); t += 0.05; }
  out.writeln("after 100 steps forward:  q = ", (state.coordinate().si_value()).reshape({-1}).select(0, 0).item<double>(), ", p = ", (state.momentum().si_value()).reshape({-1}).select(0, 0).item<double>());
  for (int k = 0; k < 100; ++k) { state = mechanics::symplectic_step(state, common::ScalarQuantity<common::Time>::from_si(-0.05), potential, kinetic, common::ScalarQuantity<common::Time>::from_si(t)); t -= 0.05; }
  out.writeln("after 100 steps backward: q = ", (state.coordinate().si_value()).reshape({-1}).select(0, 0).item<double>(), ", p = ", (state.momentum().si_value()).reshape({-1}).select(0, 0).item<double>());
  out.writeln("started at:               q = ", (start.coordinate().si_value()).reshape({-1}).select(0, 0).item<double>(), ", p = ", (start.momentum().si_value()).reshape({-1}).select(0, 0).item<double>());
}

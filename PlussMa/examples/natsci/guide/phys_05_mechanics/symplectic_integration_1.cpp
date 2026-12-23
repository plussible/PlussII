#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace mechanics = pluss::ma::natsci::physics::mechanics;
namespace common = pluss::ma::natsci::common;

using Coordinate = common::Length;
using Momentum = mechanics::CanonicalMomentum<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }  // one coordinate per state

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // a pendulum with H = p^2 / 2 + (1 - cos q): the force comes from the derivative of the potential, found automatically
  const auto energy = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).add(q.si_value().cos().neg().add(1.0)).sum(-1, false));
  };
  const auto potential = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(q.si_value().cos().neg().add(1.0).sum(-1, false));
  };
  const auto kinetic = [](const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).sum(-1, false));
  };

  const auto start = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({2.5})),
                                           common::SeriesQuantity<Momentum>::from_si(col({0.0})));
  const double e0 = (mechanics::hamiltonian(energy, start).value.si_value()).reshape({-1}).select(0, 0).item<double>();
  out.writeln("starting energy = ", e0);

  // leapfrog (symplectic) against forward Euler, about three swings in 20 time units
  for (double dt : {0.1, 0.05}) {
    auto leapfrog = start, euler = start;
    const auto step = common::ScalarQuantity<common::Time>::from_si(dt);
    const int steps = static_cast<int>(20.0 / dt);
    for (int k = 0; k < steps; ++k) {
      leapfrog = mechanics::symplectic_step(leapfrog, step, potential, kinetic);
      const auto h = mechanics::hamiltonian(energy, euler);
      euler = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(euler.coordinate().si_value().add(h.flow.coordinate.si_value().mul(dt))),
                                    common::SeriesQuantity<Momentum>::from_si(euler.momentum().si_value().add(h.flow.momentum.si_value().mul(dt))));
    }
    const double e_leap = (mechanics::hamiltonian(energy, leapfrog).value.si_value()).reshape({-1}).select(0, 0).item<double>();
    const double e_euler = (mechanics::hamiltonian(energy, euler).value.si_value()).reshape({-1}).select(0, 0).item<double>();
    out.writeln("step ", dt, ", after time 20: leapfrog energy error = ", e_leap - e0, ", Euler energy error = ", e_euler - e0);
  }

  // a negative step runs the motion backwards and returns to the start
  auto there = mechanics::symplectic_step(start, common::ScalarQuantity<common::Time>::from_si(0.5), potential, kinetic);
  auto back = mechanics::symplectic_step(there, common::ScalarQuantity<common::Time>::from_si(-0.5), potential, kinetic, common::ScalarQuantity<common::Time>::from_si(0.5));
  out.writeln("after +0.5 then -0.5: q = ", (back.coordinate().si_value()).reshape({-1}).select(0, 0).item<double>(), ", p = ", (back.momentum().si_value()).reshape({-1}).select(0, 0).item<double>());
}

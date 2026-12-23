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
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto energy = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).add(q.si_value().cos().neg().add(1.0)).sum(-1, false));
  };
  const auto potential = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(q.si_value().cos().neg().add(1.0).sum(-1, false));
  };
  const auto kinetic = [](const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).sum(-1, false));
  };
  // three pendulums released from rest at different heights, advanced together by one call per step
  auto state = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({0.5, 1.5, 2.5})), common::SeriesQuantity<Momentum>::from_si(col({0.0, 0.0, 0.0})));
  const auto start_energy = flat(mechanics::hamiltonian(energy, state).value.si_value());
  const auto step = common::ScalarQuantity<common::Time>::from_si(0.05);
  for (int k = 0; k < 200; ++k) state = mechanics::symplectic_step(state, step, potential, kinetic);
  out.writeln("after time 10:  angle    = ", flat(state.coordinate().si_value()));
  out.writeln("                momentum = ", flat(state.momentum().si_value()));
  const auto end_energy = flat(mechanics::hamiltonian(energy, state).value.si_value());
  out.writeln("energy at the start      = ", start_energy);
  out.writeln("energy at time 10        = ", end_energy);
}

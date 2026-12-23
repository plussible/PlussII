#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace mechanics = natsci::physics::mechanics;

using Coordinate = common::Length;
using Momentum = mechanics::CanonicalMomentum<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a free particle of mass m = 2 with momentum p = 1: the velocity dq/dt is p / m = 0.5, not p
  const double mass = 2.0;
  const auto free_particle = [mass](const common::SeriesQuantity<Coordinate> &, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5 / mass).sum(-1, false));
  };
  const auto state = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({0.0})), common::SeriesQuantity<Momentum>::from_si(col({1.0})));
  const auto h = mechanics::hamiltonian(free_particle, state);
  out.writeln("momentum p = ", flat(state.momentum().si_value()), ", dq/dt = ", flat(h.flow.coordinate.si_value()), ", energy = ", flat(h.value.si_value()));
  // the same energy written without the mass, H = p^2 / 2, is the unit-mass particle: dq/dt equals p
  const auto unit = [](const common::SeriesQuantity<Coordinate> &, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).sum(-1, false));
  };
  out.writeln("H = p^2 / 2 (forgot the mass): dq/dt = ", flat(mechanics::hamiltonian(unit, state).flow.coordinate.si_value()));
}

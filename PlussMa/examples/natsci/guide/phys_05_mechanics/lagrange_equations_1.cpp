#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace mechanics = pluss::ma::natsci::physics::mechanics;
namespace common = pluss::ma::natsci::common;

using Coordinate = common::Length;
using Velocity = mechanics::CoordinateRate<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }  // one coordinate per state
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a bead on a wire whose effective mass grows with position: L = (1 + q^2) v^2 / 2 - q^2 / 2
  const auto bead = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Velocity> &v, const common::SeriesQuantity<common::Time> &) {
    const auto mass = q.si_value().square().add(1.0);
    return common::SeriesQuantity<common::Energy>::from_si(mass.mul(v.si_value().square()).mul(0.5).sub(q.si_value().square().mul(0.5)).sum(-1, false));
  };
  const auto state = mechanics::make_tangent(common::SeriesQuantity<Coordinate>::from_si(col({0.0, 1.0, 2.0})),
                                             common::SeriesQuantity<Velocity>::from_si(col({1.0, 1.0, 1.0})));
  const auto result = mechanics::lagrange(bead, state);
  out.writeln("position q              = ", flat(state.coordinate().si_value()));
  out.writeln("Lagrangian L            = ", flat(result.value.si_value()));
  out.writeln("momentum p = dL/dv      = ", flat(result.momentum.si_value()));
  out.writeln("mass d2L/dv2 = 1 + q^2  = ", flat(result.mass.si_value()));
  out.writeln("acceleration (Euler-Lagrange) = ", flat(result.flow.velocity.si_value()));
}

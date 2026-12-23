#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace mechanics = pluss::ma::natsci::physics::mechanics;
namespace common = pluss::ma::natsci::common;

using Coordinate = common::Length;
using Velocity = mechanics::CoordinateRate<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the second slot of a tangent state is the velocity dq/dt. The momentum of a bead whose mass is 1 + q^2 is a different number, and feeding it in as if it were a velocity changes the acceleration
  const auto bead = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Velocity> &v, const common::SeriesQuantity<common::Time> &) {
    const auto mass = q.si_value().square().add(1.0);
    return common::SeriesQuantity<common::Energy>::from_si(mass.mul(v.si_value().square()).mul(0.5).sub(q.si_value().square().mul(0.5)).sum(-1, false));
  };
  const auto q = common::SeriesQuantity<Coordinate>::from_si(col({2.0}));
  const auto moving = mechanics::make_tangent(q, common::SeriesQuantity<Velocity>::from_si(col({1.0})));
  const auto result = mechanics::lagrange(bead, moving);
  out.writeln("velocity 1: momentum ", flat(result.momentum.si_value()), ", acceleration ", flat(result.flow.velocity.si_value()));
  const double p = flat(result.momentum.si_value())[0];
  const auto mistaken = mechanics::make_tangent(q, common::SeriesQuantity<Velocity>::from_si(col({p})));
  out.writeln("momentum ", p, " used as the velocity: acceleration ", flat(mechanics::lagrange(bead, mistaken).flow.velocity.si_value()));
}

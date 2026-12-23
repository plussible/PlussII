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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // two coordinates: a particle in a plane held by a spring, L = (vx^2 + vy^2) / 2 - (x^2 + 4 y^2) / 2
  const auto plane = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Velocity> &v, const common::SeriesQuantity<common::Time> &) {
    const auto x = q.si_value().select(-1, 0), y = q.si_value().select(-1, 1);
    return common::SeriesQuantity<common::Energy>::from_si(v.si_value().square().sum(-1, false).mul(0.5).sub(x.square().add(y.square().mul(4.0)).mul(0.5)));
  };
  const auto state = mechanics::make_tangent(common::SeriesQuantity<Coordinate>::from_si(pluss::series::make({{1.0, 0.5}, {2.0, -1.0}})),
                                             common::SeriesQuantity<Velocity>::from_si(pluss::series::make({{0.0, 1.0}, {1.0, 1.0}})));
  const auto result = mechanics::lagrange(plane, state);
  out.writeln("Lagrangian for two states   = ", flat(result.value.si_value()));
  out.writeln("momenta (px, py per state)  = ", flat(result.momentum.si_value()));
  out.writeln("mass matrices (2x2 per state) = ", flat(result.mass.si_value()));
  out.writeln("accelerations (ax, ay)      = ", flat(result.flow.velocity.si_value()));
}

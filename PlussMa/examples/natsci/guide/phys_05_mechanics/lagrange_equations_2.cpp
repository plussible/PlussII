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
  // a pendulum written as a Lagrangian, L = v^2 / 2 + cos q: the Euler-Lagrange acceleration is -sin q
  const auto pendulum = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Velocity> &v, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(v.si_value().square().mul(0.5).add(q.si_value().cos()).sum(-1, false));
  };
  const auto angles = std::vector<double>{0.2, 1.0, 2.0, 3.0};
  const auto state = mechanics::make_tangent(common::SeriesQuantity<Coordinate>::from_si(col(angles)), common::SeriesQuantity<Velocity>::from_si(col({0.7, 0.7, 0.7, 0.7})));
  const auto result = mechanics::lagrange(pendulum, state);
  std::vector<double> analytic;
  for (double q : angles) analytic.push_back(-std::sin(q));
  out.writeln("angle q                 = ", angles);
  out.writeln("momentum p = dL/dv      = ", flat(result.momentum.si_value()));
  out.writeln("acceleration            = ", flat(result.flow.velocity.si_value()));
  out.writeln("analytic -sin q         = ", analytic);
}

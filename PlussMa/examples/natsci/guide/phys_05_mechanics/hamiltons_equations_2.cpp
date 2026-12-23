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
  // a pendulum, H = p^2 / 2 + (1 - cos q): compare the automatic flow with the analytic one, dp/dt = -sin q
  const auto energy = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).add(q.si_value().cos().neg().add(1.0)).sum(-1, false));
  };
  const auto angles = std::vector<double>{0.2, 1.0, 2.0, 3.0};
  const auto state = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col(angles)), common::SeriesQuantity<Momentum>::from_si(col({0.0, 0.0, 0.0, 0.0})));
  const auto h = mechanics::hamiltonian(energy, state);
  std::vector<double> analytic;
  for (double q : angles) analytic.push_back(-std::sin(q));
  out.writeln("angle q                    = ", angles);
  out.writeln("dp/dt from the Hamiltonian = ", flat(h.flow.momentum.si_value()));
  out.writeln("analytic -sin q            = ", analytic);
}

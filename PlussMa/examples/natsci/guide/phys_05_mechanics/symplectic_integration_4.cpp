#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace mechanics = pluss::ma::natsci::physics::mechanics;
namespace common = pluss::ma::natsci::common;

using Coordinate = common::Length;
using Momentum = mechanics::CanonicalMomentum<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a small-swing pendulum (period 2 pi = 6.28): the leapfrog rule keeps the energy bounded only while the step is below 2 time units
  const auto energy = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).add(q.si_value().cos().neg().add(1.0)).sum(-1, false));
  };
  const auto potential = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(q.si_value().cos().neg().add(1.0).sum(-1, false));
  };
  const auto kinetic = [](const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(p.si_value().square().mul(0.5).sum(-1, false));
  };
  const auto start = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({0.3})), common::SeriesQuantity<Momentum>::from_si(col({0.0})));
  const double e0 = (mechanics::hamiltonian(energy, start).value.si_value()).reshape({-1}).select(0, 0).item<double>();
  for (double dt : {0.1, 1.0, 1.9, 2.1}) {
    auto state = start;
    double worst = 0.0;
    for (int k = 0; k < 200; ++k) {
      state = mechanics::symplectic_step(state, common::ScalarQuantity<common::Time>::from_si(dt), potential, kinetic);
      worst = std::max(worst, std::abs((mechanics::hamiltonian(energy, state).value.si_value()).reshape({-1}).select(0, 0).item<double>() - e0));
    }
    out.writeln("step ", dt, ": largest energy error in 200 steps = ", worst, ", final angle = ", (state.coordinate().si_value()).reshape({-1}).select(0, 0).item<double>());
  }
}

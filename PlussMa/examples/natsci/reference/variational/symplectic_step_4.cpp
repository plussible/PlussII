#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <algorithm>
#include <vector>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using Coordinate = common::Length;  // any dimension works; a length stands for a position or an angle
  using Velocity = mechanics::CoordinateRate<Coordinate>;
  using Momentum = mechanics::CanonicalMomentum<Coordinate>;
  using Time = SeriesQuantity<common::Time>;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  // one coordinate per state: a list of numbers becomes a column of shape [n, 1]
  const auto col = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({static_cast<std::int64_t>(v.size()), 1}); };
  const auto energy = [](const pluss::Series &s) { return SeriesQuantity<common::Energy>::from_si(s); };
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &) { return energy(q.si_value().cos().neg().add(1.0).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.1, 0.5, 1.5})), SeriesQuantity<Momentum>::from_si(col({0.0, 0.0, 0.0})));
  const auto h = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) s = mechanics::symplectic_step(s, h, potential, kinetic);
  out.writeln("angles after 1 s =", flat(s.coordinate().si_value()));
  out.writeln("small-angle cos(1) * q0 =", flat(pluss::series::make({0.1, 0.5, 1.5}).mul(std::cos(1.0))));
}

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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto softspring = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Momentum> &p, const Time &t) {
    return energy(p.si_value().square().mul(0.5).add(q.si_value().square().mul(t.si_value().add(1.0).unsqueeze(-1)).mul(0.5)).sum(-1, false));
  };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto h = mechanics::hamiltonian(softspring, s, ScalarQuantity<common::Time>::from_si(3.0));
  out.writeln("dp/dt =", flat(h.flow.momentum.si_value()), " (-4 q = -2)");
}

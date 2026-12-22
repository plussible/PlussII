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
  const auto potential = [&](const SeriesQuantity<Coordinate> &q, const Time &t) { return energy(q.si_value().square().mul(t.si_value().add(1.0).unsqueeze(-1)).mul(0.5).sum(-1, false)); };
  const auto kinetic = [&](const SeriesQuantity<Momentum> &p, const Time &) { return energy(p.si_value().square().mul(0.5).sum(-1, false)); };
  const auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(col({1.0})), SeriesQuantity<Momentum>::from_si(col({0.0})));
  const auto early = mechanics::symplectic_step(s, ScalarQuantity<common::Time>::from_si(0.1), potential, kinetic);
  const auto late = mechanics::symplectic_step(s, ScalarQuantity<common::Time>::from_si(0.1), potential, kinetic, ScalarQuantity<common::Time>::from_si(9.0));
  out.writeln("momentum after a step at t = 0 :", flat(early.momentum().si_value()));
  out.writeln("momentum after a step at t = 9 :", flat(late.momentum().si_value()));
}

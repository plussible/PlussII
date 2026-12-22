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
  const auto linear = [&](const SeriesQuantity<Coordinate> &q, const SeriesQuantity<Velocity> &v, const Time &) {
    return energy(v.si_value().mul(q.si_value()).sum(-1, false));
  };
  const auto s = mechanics::make_tangent(SeriesQuantity<Coordinate>::from_si(col({0.5})), SeriesQuantity<Velocity>::from_si(col({1.0})));
  try {
    mechanics::lagrange(linear, s);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

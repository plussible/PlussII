#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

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
  // a state needs one momentum for every coordinate; a mismatch is rejected when the state is built
  try {
    (void)mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({1.0, 2.0})), common::SeriesQuantity<Momentum>::from_si(pluss::series::make({0.5, -1.0, 2.0})));
  } catch (const pluss::Error &e) {
    out.writeln("mismatched shapes: ", e.message());
  }
  // a Hamiltonian that returns the wrong number of values is rejected when it is evaluated
  const auto wrong = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Momentum> &, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(q.si_value().square().mul(0.5));   // one value per coordinate, not per state
  };
  const auto state = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({1.0, 2.0})), common::SeriesQuantity<Momentum>::from_si(col({0.5, -1.0})));
  try {
    (void)mechanics::hamiltonian(wrong, state);
  } catch (const pluss::Error &e) {
    out.writeln("wrong energy layout: ", e.message());
  }
}

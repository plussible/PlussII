#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace mechanics = natsci::physics::mechanics;

using Coordinate = common::Length;
using Momentum = mechanics::CanonicalMomentum<Coordinate>;

static pluss::Series col(std::vector<double> v) { const auto n = static_cast<std::int64_t>(v.size()); return pluss::series::make(v).to(pluss::ScalarType::Float64).reshape({n, 1}); }  // one coordinate per state
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a unit mass on a spring, H = (q^2 + p^2) / 2, for two starting points at once
  const auto spring = [](const common::SeriesQuantity<Coordinate> &q, const common::SeriesQuantity<Momentum> &p, const common::SeriesQuantity<common::Time> &) {
    return common::SeriesQuantity<common::Energy>::from_si(q.si_value().square().add(p.si_value().square()).mul(0.5).sum(-1, false));
  };
  const auto state = mechanics::make_phase(common::SeriesQuantity<Coordinate>::from_si(col({1.0, 3.0})),
                                           common::SeriesQuantity<Momentum>::from_si(col({0.5, -2.0})));
  const auto h = mechanics::hamiltonian(spring, state);
  out.writeln("position q                = ", flat(state.coordinate().si_value()));
  out.writeln("momentum p                = ", flat(state.momentum().si_value()));
  out.writeln("energy H                  = ", flat(h.value.si_value()));
  out.writeln("dq/dt = dH/dp             = ", flat(h.flow.coordinate.si_value()));
  out.writeln("dp/dt = -dH/dq            = ", flat(h.flow.momentum.si_value()));
}

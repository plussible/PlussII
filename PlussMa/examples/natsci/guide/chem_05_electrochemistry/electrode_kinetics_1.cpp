#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // current density (A/m^2) at overpotentials from -0.2 V to +0.2 V, exchange current 10 A/m^2, symmetric transfer
  const auto eta = vec({-0.20, -0.10, -0.01, 0.0, 0.01, 0.10, 0.20});
  const auto t = vec({298.15, 298.15, 298.15, 298.15, 298.15, 298.15, 298.15});
  const auto i = ec::butler_volmer(eta, 10.0, 0.5, 0.5, t);
  out.writeln("overpotential (V)     ", flat(eta));
  out.writeln("current density       ", flat(i));
  // asymmetric transfer coefficients: anodic 0.7, cathodic 0.3 bends the curve
  const auto j = ec::butler_volmer(eta, 10.0, 0.7, 0.3, t);
  out.writeln("asymmetric (0.7/0.3)  ", flat(j));
  // an exchange current that varies with the lane: three electrodes at the same overpotential
  const auto k = ec::butler_volmer(vec({0.05, 0.05, 0.05}), vec({0.001, 1.0, 1000.0}), 0.5, 0.5, vec({298.15, 298.15, 298.15}));
  out.writeln("i0 = 0.001, 1, 1000   ", flat(k));
}

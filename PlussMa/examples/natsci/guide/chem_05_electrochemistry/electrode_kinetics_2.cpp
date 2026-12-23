#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto t = vec({298.15});
  // Tafel slope in V per decade for three transfer coefficients
  out.writeln("Tafel slope (mV/decade), alpha = 0.3, 0.5, 0.7  ",
              std::vector<double>{flat(ec::tafel_slope(0.3, t))[0] * 1000.0, flat(ec::tafel_slope(0.5, t))[0] * 1000.0,
                                  flat(ec::tafel_slope(0.7, t))[0] * 1000.0});
  // measured slope from two points on the high-overpotential branch
  const auto i1 = ec::butler_volmer(vec({0.30}), 1e-3, 0.5, 0.5, t);
  const auto i2 = ec::butler_volmer(vec({0.35}), 1e-3, 0.5, 0.5, t);
  out.writeln("currents at 0.30 and 0.35 V   ", std::vector<double>{flat(i1)[0], flat(i2)[0]});
  out.writeln("measured slope (mV/decade)    ", std::vector<double>{50.0 / std::log10(flat(i2)[0] / flat(i1)[0])});
  // the slope grows with temperature
  out.writeln("slope at 280, 300, 340 K (mV) ", flat(ec::tafel_slope(0.5, vec({280.0, 300.0, 340.0})).mul(1000.0)));
}

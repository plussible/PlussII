#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto t = vec({298.15});
  // Tafel slope in V per decade for three transfer coefficients
  out.writeln("Tafel slope (mV/decade), alpha = 0.3, 0.5, 0.7  ",
              std::vector<double>{(ec::tafel_slope(0.3, t)).reshape({-1}).select(0, 0).item<double>() * 1000.0, (ec::tafel_slope(0.5, t)).reshape({-1}).select(0, 0).item<double>() * 1000.0,
                                  (ec::tafel_slope(0.7, t)).reshape({-1}).select(0, 0).item<double>() * 1000.0});
  // measured slope from two points on the high-overpotential branch
  const auto i1 = ec::butler_volmer(vec({0.30}), 1e-3, 0.5, 0.5, t);
  const auto i2 = ec::butler_volmer(vec({0.35}), 1e-3, 0.5, 0.5, t);
  out.writeln("currents at 0.30 and 0.35 V   ", std::vector<double>{(i1).reshape({-1}).select(0, 0).item<double>(), (i2).reshape({-1}).select(0, 0).item<double>()});
  out.writeln("measured slope (mV/decade)    ", std::vector<double>{50.0 / std::log10((i2).reshape({-1}).select(0, 0).item<double>() / (i1).reshape({-1}).select(0, 0).item<double>())});
  // the slope grows with temperature
  out.writeln("slope at 280, 300, 340 K (mV) ", ec::tafel_slope(0.5, vec({280.0, 300.0, 340.0})).mul(1000.0));
}

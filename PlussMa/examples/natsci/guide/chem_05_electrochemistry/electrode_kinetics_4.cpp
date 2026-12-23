#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a fuel cell: reversible voltage 1.18 V, exchange current 1 A/m^2, area resistance 5e-5 ohm m^2, limiting current 1.2e4 A/m^2
  const auto i = vec({1.0, 1e2, 1e3, 5e3, 1e4, 1.15e4});
  const auto t = vec({333.15, 333.15, 333.15, 333.15, 333.15, 333.15});
  const auto v = ec::polarisation_voltage(i, vec({1.18, 1.18, 1.18, 1.18, 1.18, 1.18}), 1.0, 0.5, 5e-5, 1.2e4, 2.0, t);
  out.writeln("current (A/m^2)  ", flat(i));
  out.writeln("voltage (V)      ", flat(v));
  out.writeln("power (W/m^2)    ", flat(v.mul(i)));
}

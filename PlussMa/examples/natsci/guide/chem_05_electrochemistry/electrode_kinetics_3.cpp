#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the overpotential needed to drive a given current, over seven decades, with i0 = 2 A/m^2
  const auto i = vec({1e-3, 1e-1, 1.0, 10.0, 1e2, 1e3, 1e4});
  const auto t = vec({333.15, 333.15, 333.15, 333.15, 333.15, 333.15, 333.15});
  const auto eta = ec::overpotential(i, 2.0, 0.55, 0.45, t);
  out.writeln("current (A/m^2)     ", flat(i));
  out.writeln("overpotential (V)   ", flat(eta));
  // check by going forward again
  out.writeln("round trip current  ", flat(ec::butler_volmer(eta, 2.0, 0.55, 0.45, t)));
  // heating the electrode raises the exchange current (activation energy 50 kJ/mol) and lowers the overpotential
  const auto temp = vec({298.15, 318.15, 338.15});
  const auto i0 = ec::exchange_current_arrhenius(vec({1.0, 1.0, 1.0}), 50e3, temp, 298.15);
  out.writeln("exchange current at 25/45/65 C  ", flat(i0));
  out.writeln("overpotential for 100 A/m^2 (V) ", flat(ec::overpotential(vec({100.0, 100.0, 100.0}), i0, 0.5, 0.5, temp)));
}

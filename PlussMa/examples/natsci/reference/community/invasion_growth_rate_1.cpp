#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({1.0, 1.0});
  const auto a = pluss::make_series({-1.0, -0.5, -0.5, -1.0}).reshape({2, 2});
  out.writeln("species 1 resident:", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 0.0})).items<double>());
  out.writeln("species 2 resident:", com::invasion_growth_rate(r, a, pluss::make_series({0.0, 1.0})).items<double>());
  out.writeln("both resident:     ", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 1.0})).items<double>());
}

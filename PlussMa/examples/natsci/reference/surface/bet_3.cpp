#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto x = pluss::series::make({0.1, 0.3, 0.6});
  out.writeln("one layer =", flat(chemistry::surface::bet(x, 20.0, 1.0)));
  out.writeln("Langmuir  =", flat(x.mul(20.0).div(x.mul(20.0).add(1.0))));
  out.writeln("40 layers =", flat(chemistry::surface::bet(x, 20.0, 40.0)));
  out.writeln("unlimited =", flat(chemistry::surface::bet(x, 20.0)));
}

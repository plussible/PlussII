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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = pluss::series::make({{1.0, 0.0}, {1.0, 1.0}, {1.0, 10.0}});
  const auto k = pluss::series::make({4.0, 1.0});
  const auto theta = chemistry::surface::langmuir_competitive(p, k);
  out.writeln("shape =", theta.sizes());
  out.writeln("coverage of the first gas =", flat(theta.select(1, 0)));
  out.writeln("coverage of the second gas =", flat(theta.select(1, 1)));
}

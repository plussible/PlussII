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
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = pluss::series::make({1.0, 1.0});
  const auto k = pluss::series::make({4.0, 1.0});
  const auto theta = chemistry::surface::langmuir_competitive(p, k);
  out.writeln("coverages =", theta, " free sites =", 1.0 - theta.sum().reshape({-1}).select(0, 0).item<double>(), " 1/(1 + sum K P) =", 1.0 / 6.0);
}

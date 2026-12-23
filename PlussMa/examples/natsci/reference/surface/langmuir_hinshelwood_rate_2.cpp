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
  const auto pa = pluss::series::make({1.0, 10.0, 100.0, 1000.0});
  const auto rate = chemistry::surface::langmuir_hinshelwood_rate(pa, pluss::series::full({4}, 1.0, f64), 1.0, 1.0, 1.0);
  out.writeln("rate =", flat(rate));
}

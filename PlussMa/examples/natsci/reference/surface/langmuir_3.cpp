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
  const auto t = pluss::series::make({250.0, 300.0, 350.0, 400.0});
  const auto k = t.mul(gas_constant).reciprocal().mul(20000.0).exp().mul(1e-6);
  out.writeln("temperature =", flat(t));
  out.writeln("K (per Pa) =", flat(k));
  out.writeln("coverage at 1 kPa =", flat(chemistry::surface::langmuir(pluss::series::full({4}, 1000.0, f64), k)));
}

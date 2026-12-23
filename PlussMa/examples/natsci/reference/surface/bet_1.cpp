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
  const auto x = pluss::series::make({0.05, 0.1, 0.2, 0.3, 0.5});
  const auto q = chemistry::surface::bet(x, 50.0);
  const auto formula = x.mul(50.0).div(x.neg().add(1.0)).div(x.neg().add(1.0).add(x.mul(50.0)));
  out.writeln("q / q_m =", flat(q));
  out.writeln("formula =", flat(formula));
}

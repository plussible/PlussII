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
  const auto p = pluss::series::make({1e2, 1e3, 1e4});
  const auto theta = chemistry::surface::temkin(p, 1e-3, 8000.0, 300.0);
  out.writeln("coverage =", flat(theta));
  out.writeln("difference per decade =", flat(theta)[1] - flat(theta)[0], flat(theta)[2] - flat(theta)[1], " (R T / b) ln 10 =", gas_constant * 300.0 / 8000.0 * std::log(10.0));
}

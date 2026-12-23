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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto pressure = [&](const pluss::Series &theta, const pluss::Series &t) {
    const auto q = theta.mul(0.5).neg().add(1.0).mul(30000.0);
    const auto k = t.mul(gas_constant).reciprocal().mul(q).exp().mul(1e-6);
    return theta.div(k.mul(theta.neg().add(1.0)));
  };
  const auto theta = pluss::series::make({0.05, 0.25, 0.5, 0.75});
  const auto t = pluss::series::full({4}, 300.0, f64);
  out.writeln("heat =", flat(chemistry::surface::isosteric_heat(pressure, theta, t)));
  out.writeln("Q(theta) =", flat(theta.mul(0.5).neg().add(1.0).mul(30000.0)));
}

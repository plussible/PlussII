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
  out.print_defaults(PrintOptions{}.fixed(3));
  const double q0 = 25000.0;
  const auto pressure = [&](const pluss::Series &theta, const pluss::Series &t) {
    const auto k = t.mul(gas_constant).reciprocal().mul(q0).exp().mul(1e-6);
    return theta.div(k.mul(theta.neg().add(1.0)));
  };
  const auto theta = pluss::series::full({4}, 0.3, f64);
  const auto t = pluss::series::make({200.0, 300.0, 400.0, 500.0});
  out.writeln("heat =", flat(chemistry::surface::isosteric_heat(pressure, theta, t)));
}

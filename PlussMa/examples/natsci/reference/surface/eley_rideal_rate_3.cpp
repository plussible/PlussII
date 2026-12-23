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
  const auto pa = pluss::series::make({0.1, 0.5, 2.0});
  const auto pb = pluss::series::full({3}, 3.0, f64);
  const auto rate = chemistry::surface::eley_rideal_rate(pa, pb, 2.0, 5.0);
  out.writeln("rate =", flat(rate));
  out.writeln("k theta_A P_B =", flat(chemistry::surface::langmuir(pa, 2.0).mul(pb).mul(5.0)));
}

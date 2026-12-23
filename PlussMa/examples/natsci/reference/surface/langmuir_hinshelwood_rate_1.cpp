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
  const auto pa = pluss::series::arange(0, 81, 1, f64).mul(0.1);
  const auto rate = chemistry::surface::langmuir_hinshelwood_rate(pa, pluss::series::full({81}, 3.0, f64), 1.0, 1.0, 1.0);
  const auto best = rate.eq(rate.amax()).to(f64);
  out.writeln("largest rate =", flat(rate.amax())[0], " at P_A =", flat(pa.mul(best).sum().div(best.sum()))[0]);
  out.writeln("exact: P_A = 4, rate =", 3.0 / (4.0 * 4.0));
}

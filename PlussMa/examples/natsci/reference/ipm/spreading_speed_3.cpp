#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double b = 1.0;
  const auto laplace = [&](const pluss::Series &s) { return s.square().mul(-b * b).add(1.0).reciprocal(); };
  const auto gaussian = [&](const pluss::Series &s) { return s.square().mul(b * b).exp(); };
  const auto ln_r0 = pluss::make_series({1.0});
  out.writeln("Laplace  =", ipm::spreading_speed(ln_r0, laplace, 1.0 / b).items<double>());
  out.writeln("Gaussian =", ipm::spreading_speed(ln_r0, gaussian, 10.0).items<double>(), " of equal variance 2 b^2");
  try {
    ipm::spreading_speed(pluss::make_series({0.0}), gaussian, 10.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

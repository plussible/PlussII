#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mgf = [](const pluss::Series &s) { return s.square().mul(0.5).exp(); };
  const auto ln_r0 = pluss::make_series({0.1, 0.5, 1.0, 2.0});
  out.writeln("ln R0 =", ln_r0.items<double>());
  out.writeln("speed =", ipm::spreading_speed(ln_r0, mgf, 10.0).items<double>());
  out.writeln("exact =", ln_r0.mul(2.0).sqrt().items<double>());
}

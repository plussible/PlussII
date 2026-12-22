#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double sigma = 2.0;
  const auto mgf = [&](const pluss::Series &s) { return s.square().mul(0.5 * sigma * sigma).exp(); };
  const auto ln_r0 = pluss::make_series({std::log(3.0)});
  out.writeln("speed =", ipm::spreading_speed(ln_r0, mgf, 5.0).items<double>(), " exact", sigma * std::sqrt(2.0 * std::log(3.0)));
}

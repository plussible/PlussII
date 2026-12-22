#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto z0 = pluss::make_series({0.6, 0.9, 1.2});
  const auto tc = z0.div(9.80665).sqrt();
  const auto one = z0.mul(0.0);
  const auto s = loc::lipm_state(one.add(0.05), one.add(0.2), one.add(0.5), tc);
  out.writeln("time constant =", tc.items<double>());
  out.writeln("x after 0.5 s =", s.x.items<double>());
}

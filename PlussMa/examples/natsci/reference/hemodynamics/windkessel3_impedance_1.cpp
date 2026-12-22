#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto z = hemo::windkessel3_impedance(pluss::make_series({0.0, 1e6}), 0.05, 1.0, 1.5);
  out.writeln("omega  =", std::vector<double>{0.0, 1e6});
  out.writeln("Re Z   =", z.re.items<double>(), " (Zc + R = 1.05 at omega = 0, Zc = 0.05 at the high frequency)");
  out.writeln("|Im Z| =", z.im.abs().items<double>());
}

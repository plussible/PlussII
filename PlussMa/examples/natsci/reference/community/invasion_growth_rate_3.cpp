#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto strength = pluss::make_series({0.5, 1.0, 1.5});
  const auto r = pluss::make_series({1.0, 1.0});
  const auto off = strength.neg().unsqueeze(-1);
  const auto a = pluss::series::pile({pluss::series::unite({off.mul(0.0).sub(1.0), off}, -1), pluss::series::unite({off, off.mul(0.0).sub(1.0)}, -1)}, -2);
  out.writeln("shape =", a.sizes());
  out.writeln("invader's rate =", com::invasion_growth_rate(r, a, pluss::make_series({1.0, 0.0})).select(1, 1).items<double>());
}

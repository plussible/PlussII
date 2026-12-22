#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto m = pluss::make_series({0.1, 0.4, 0.8, 0.95});
  const auto one = m.mul(0.0).add(1.0);
  out.writeln("m  =", m.items<double>());
  out.writeln("R* =", com::r_star(one, one.mul(2.0), m).items<double>());
}

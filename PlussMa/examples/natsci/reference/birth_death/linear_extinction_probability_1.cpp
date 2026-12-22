#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = pluss::make_series({0.5, 1.0, 2.0, 5.0, 20.0});
  const auto n0 = t.mul(0.0).add(1.0);
  out.writeln("t =", t.items<double>());
  out.writeln("P =", bd::linear_extinction_probability(n0, 1.0, 0.5, t).items<double>());
}

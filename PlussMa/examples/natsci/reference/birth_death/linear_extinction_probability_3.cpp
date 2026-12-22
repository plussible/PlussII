#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({1.0, 2.0, 5.0});
  const auto t = pluss::make_series({4.0, 4.0, 4.0});
  out.writeln("P =", bd::linear_extinction_probability(n0, 1.0, 1.0, t).items<double>(), " exact", n0.mul(0.0).add(0.8).pow(n0).items<double>());
  try {
    bd::linear_extinction_probability(n0, 0.0, 1.0, t);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

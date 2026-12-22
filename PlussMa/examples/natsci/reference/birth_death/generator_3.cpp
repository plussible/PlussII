#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto birth = pluss::make_series({0.0, 1.0, 0.0,  0.0, 2.0, 0.0}).reshape({2, 3});
  const auto death = pluss::make_series({0.0, 0.5, 1.0,  0.0, 0.5, 1.0}).reshape({2, 3});
  const auto q = bd::generator(birth, death);
  out.writeln("shape =", q.sizes());
  out.writeln("lane 1, row 1 =", q.select(0, 1).select(0, 1).items<double>());
  try {
    bd::generator(birth, death.slice(-1, 0, 2, 1));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

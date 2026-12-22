#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto sizes = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..5
  const auto birth = sizes.mul(0.0);
  const auto death = sizes.mul(0.5);                                                       // each individual dies at rate 0.5
  const auto q = bd::generator(birth, death);
  for (int n = 0; n < 6; ++n)
    out.writeln("row", n, q.select(0, n).items<double>());
  out.writeln("row sums =", q.sum(-1, false).items<double>());
}

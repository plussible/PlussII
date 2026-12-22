#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto sizes = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..5
  const auto birth = sizes.mul(0.0);
  const auto death = sizes.mul(0.5);                                                       // each individual dies at rate 0.5
  const auto q = bd::generator(birth, death);
  const auto p0 = sizes.eq(5.0).to(pluss::ScalarType::Float64);
  for (double t : {0.0, 1.0, 3.0, 8.0}) {
    const auto p = bd::transient(q, p0, t);
    out.writeln("t =", t, " mean =", p.mul(sizes).sum().item<double>(), " exact", 5.0 * std::exp(-0.5 * t), " P(extinct) =", p.select(0, 0).item<double>(), " exact", std::pow(1.0 - std::exp(-0.5 * t), 5.0));
  }
}

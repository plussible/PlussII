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
  const auto tau = bd::mean_time_to_extinction(q);
  const auto k = pluss::series::arange(1.0, 6.0, 1.0, pluss::ScalarType::Float64);
  out.writeln("tau   =", tau.items<double>());
  out.writeln("exact =", k.reciprocal().cumsum(0).div(0.5).items<double>());
}

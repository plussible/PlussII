#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto sizes = pluss::series::arange(0.0, 31.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..30
  const auto birth = sizes.mul(sizes.div(30.0).neg().add(1.0)).mul(1.5);                   // 1.5 n (1 - n / 30); zero at 30
  const auto death = sizes;                                                                // per-capita death rate 1
  const auto q = bd::generator(birth, death);
  const auto tau = bd::mean_time_to_extinction(q);
  out.writeln("sizes 1, 5, 10, 20, 30 =", pluss::series::pile({tau.select(0, 0), tau.select(0, 4), tau.select(0, 9), tau.select(0, 19), tau.select(0, 29)}, 0).items<double>());
}

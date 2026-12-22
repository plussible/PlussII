#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto sizes = pluss::series::arange(0.0, 21.0, 1.0, pluss::ScalarType::Float64);
  const auto rate = pluss::make_series({0.6, 0.9, 1.2}).reshape({3, 1});
  const auto birth = sizes.mul(sizes.div(20.0).neg().add(1.0)).mul(rate);
  const auto death = rate.mul(0.0).add(sizes);
  const auto tau = bd::mean_time_to_extinction(bd::generator(birth, death));
  out.writeln("shape =", tau.sizes());
  out.writeln("time from size 10 =", tau.select(1, 9).items<double>());
}

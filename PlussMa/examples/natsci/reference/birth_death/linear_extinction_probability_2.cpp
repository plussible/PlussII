#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto sizes = pluss::series::arange(0.0, 251.0, 1.0, pluss::ScalarType::Float64);
  const auto birth = sizes.mul(1.0).mul(sizes.lt(250.0).to(pluss::ScalarType::Float64));
  const auto q = bd::generator(birth, sizes.mul(0.5));
  const auto p = bd::transient(q, sizes.eq(1.0).to(pluss::ScalarType::Float64), 2.0);
  out.writeln("closed form =", bd::linear_extinction_probability(pluss::make_series({1.0}), 1.0, 0.5, pluss::make_series({2.0})).items<double>());
  out.writeln("chain       =", p.select(0, 0).item<double>());
}

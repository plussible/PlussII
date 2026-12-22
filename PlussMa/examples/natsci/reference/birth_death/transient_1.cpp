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
  const auto p = bd::transient(q, p0, 1.0);
  const auto coefficient = pluss::make_series({1.0, 5.0, 10.0, 10.0, 5.0, 1.0});
  const double alive = std::exp(-0.5);
  const auto exact = coefficient.mul(sizes.mul(std::log(alive)).exp()).mul(sizes.neg().add(5.0).mul(std::log(1.0 - alive)).exp());
  out.writeln("p     =", p.items<double>());
  out.writeln("exact =", exact.items<double>());
}

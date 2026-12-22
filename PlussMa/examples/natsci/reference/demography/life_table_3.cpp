#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto ages = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);
  const auto l = ages.mul(std::log(0.8)).exp();
  const auto m1 = pluss::make_series({0.0, 0.0, 1.5, 2.0, 2.0, 1.0});
  const auto both_m = pluss::series::pile({m1, m1.mul(1.5)}, 0);
  const auto both_l = pluss::series::pile({l, l}, 0);
  const auto t = demo::life_table(both_l, both_m);
  out.writeln("R0 =", t.r0.items<double>());
  out.writeln("r  =", t.r.items<double>());
  const auto half = demo::life_table(l, m1, ages.mul(0.5), 60, ages.mul(0.0).add(0.5));
  out.writeln("half-year ages: r =", half.r.item<double>());
}

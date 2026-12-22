#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto ages = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);
  const auto l = ages.mul(std::log(0.8)).exp();
  const auto m = pluss::make_series({0.0, 0.0, 1.5, 2.0, 2.0, 1.0});
  const auto t = demo::life_table(l, m);
  out.writeln("stable age distribution =", t.stable_age.items<double>());
  out.writeln("sum                     =", t.stable_age.sum().item<double>());
  out.writeln("reproductive value      =", t.reproductive_value.items<double>());
}

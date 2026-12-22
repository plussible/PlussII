#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto ages = pluss::series::arange(0.0, 6.0, 1.0, pluss::ScalarType::Float64);
  const auto l = ages.mul(std::log(0.8)).exp();
  const auto m = pluss::make_series({0.0, 0.0, 1.5, 2.0, 2.0, 1.0});
  const auto t = demo::life_table(l, m);
  out.writeln("R0 =", t.r0.item<double>(), " generation time =", t.cohort_generation_time.item<double>());
  out.writeln("r  =", t.r.item<double>(), " lambda =", t.lambda.item<double>());
  out.writeln("sum l m e^(-r x) =", l.mul(m).mul(ages.mul(t.r).neg().exp()).sum().item<double>());
}

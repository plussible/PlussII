#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace step_growth = pluss::subsp::natsci::chemistry::step_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto k_eq = pluss::series::make({1.0, 4.0, 100.0});
  const auto rate = sg::reversible_rates(0.05, k_eq, 2.0);
  const auto y0 = pluss::series::zeros({3, 2}, f64);
  const auto y = dynamics::simulate(rate, y0, 0.0, 5000.0, 10000);
  const auto p = y.select(1, 0);
  out.writeln("p =", flat(p), " expected =", flat(k_eq.sqrt().div(k_eq.sqrt().add(1.0))));
  out.writeln("X_n =", flat(p.neg().add(1.0).reciprocal()), " expected =", flat(k_eq.sqrt().add(1.0)));
}

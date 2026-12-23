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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto rate = sg::reversible_rates(0.05, 4.0, 2.0, 20.0);
  const auto y = dynamics::simulate(rate, pluss::series::make({0.0, 0.0}), 0.0, 2000.0, 20000);
  out.writeln("p =", flat(y)[0], " irreversible p =", flat(sg::conversion_second_order(pluss::series::make({2000.0}), 0.05, 2.0))[0]);
}

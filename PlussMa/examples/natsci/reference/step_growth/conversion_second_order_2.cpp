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
  out.print_defaults(PrintOptions{}.fixed(8));
  const dynamics::RateFn rate = [](const pluss::Series &y) { return y.neg().add(1.0).square().mul(0.05); };
  const auto numeric = dynamics::simulate(rate, pluss::series::make({0.0}), 0.0, 100.0, 400);
  const auto closed = sg::conversion_second_order(pluss::series::make({100.0}), 0.01, 5.0);
  out.writeln("integrated =", flat(numeric)[0], " closed form =", flat(closed)[0]);
}

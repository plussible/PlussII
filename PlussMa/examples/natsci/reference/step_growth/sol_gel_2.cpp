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
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double fa = (1.0 - std::sqrt(1.0 - 4.0 * 0.81 * 0.19)) / 1.62;
  const double fb = 0.1 + 0.9 * fa * fa;
  const auto s = sg::sol_gel(pluss::series::make({0.9}), pluss::series::make({1.0}), 3.0, 2.0);
  out.writeln("F_A =", s.f_a.reshape({-1}).select(0, 0), " exact", fa, " F_B =", s.f_b.reshape({-1}).select(0, 0), " exact", fb);
  out.writeln("sol =", s.sol_fraction.reshape({-1}).select(0, 0), " exact", (fa * fa * fa + 1.5 * fb * fb) / 2.5);
}

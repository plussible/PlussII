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
  const auto f = pluss::series::make({3.0, 4.0, 3.0});
  const auto g = pluss::series::make({2.0, 4.0, 2.0});
  const auto r = pluss::series::make({1.0, 1.0, 0.75});
  const auto pc = r.mul(f.sub(1.0)).mul(g.sub(1.0)).rsqrt();
  const auto s = sg::sol_gel(pc.mul(1.02), r, f, g);
  out.writeln("critical conversion =", flat(pc));
  out.writeln("sol just beyond =", flat(s.sol_fraction));
}

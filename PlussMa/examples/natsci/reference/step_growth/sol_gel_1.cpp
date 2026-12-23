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
  const auto pa = pluss::series::make({0.5, 0.7, 0.7072, 0.8, 0.9, 1.0});
  const auto r = pluss::series::ones({6}, f64);
  const auto s = sg::sol_gel(pa, r, 3.0, 2.0);
  out.writeln("sol =", flat(s.sol_fraction));
  out.writeln("gel =", flat(s.gel_fraction));
}

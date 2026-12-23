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
  const auto pa = pluss::series::arange(0, 101, 1, f64).mul(0.005).add(0.5);
  const auto s = sg::sol_gel(pa, pluss::series::ones({101}, f64), 4.0, 2.0);
  const auto gelled = s.gel_fraction.gt(1e-6).to(f64).sum();
  out.writeln("conversions with a gel =", flat(gelled)[0], " of 101; sol at the ends =", flat(s.sol_fraction.select(0, 0))[0], flat(s.sol_fraction.select(0, 100))[0]);
}

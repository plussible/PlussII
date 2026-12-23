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
  const auto t = pluss::series::make({20.0, 100.0, 1000.0, 10000.0});
  const auto p = sg::conversion_second_order(t, 0.01, 5.0);
  out.writeln("p =", flat(p));
  out.writeln("1 / (1 - p) =", flat(p.neg().add(1.0).reciprocal()), " 1 + k c0 t =", flat(t.mul(0.05).add(1.0)));
}

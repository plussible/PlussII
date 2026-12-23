#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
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
  const auto f1 = pluss::series::make({0.1, 0.3, 0.5, 0.7, 0.9});
  const auto f2 = f1.neg().add(1.0);
  const double r1 = 0.52, r2 = 0.46;
  const auto ratio = f1.div(f2).mul(f1.mul(r1).add(f2)).div(f1.add(f2.mul(r2)));
  out.writeln("Mayo-Lewis =", flat(polymers::mayo_lewis(f1, r1, r2)));
  out.writeln("from the ratio =", flat(ratio.div(ratio.add(1.0))));
}

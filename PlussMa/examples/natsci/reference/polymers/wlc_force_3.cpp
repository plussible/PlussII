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
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto z = pluss::series::make({0.9, 0.99, 0.999});
  const auto f = polymers::wlc_force(z, 50.0, 4.11);
  out.writeln("f (1 - z)^2 =", f.mul(z.neg().add(1.0).square()));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto model = tis::fung(10.0, 2.0);
  const auto lambda = pluss::make_series({1.05, 1.15, 1.25});
  out.writeln("uniaxial    =", tis::uniaxial_stress(model, lambda).items<double>());
  out.writeln("equibiaxial =", tis::equibiaxial_stress(model, lambda).items<double>());
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto model = tis::mooney_rivlin(15.0, 5.0);
  const auto lambda = pluss::make_series({1.1, 1.25, 1.5});
  out.writeln("uniaxial    =", tis::uniaxial_stress(model, lambda).items<double>());
  out.writeln("equibiaxial =", tis::equibiaxial_stress(model, lambda).items<double>());
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto model = tis::mooney_rivlin(15.0, 5.0);
  const auto lambda = pluss::make_series({1.0001});
  const double biaxial = tis::equibiaxial_stress(model, lambda).items<double>()[0] / 1e-4, uniaxial = tis::uniaxial_stress(model, lambda).items<double>()[0] / 1e-4;
  out.writeln("equibiaxial slope =", biaxial, " uniaxial slope =", uniaxial, " ratio =", biaxial / uniaxial, " 6 mu0 =", 6.0 * 40.0);
}

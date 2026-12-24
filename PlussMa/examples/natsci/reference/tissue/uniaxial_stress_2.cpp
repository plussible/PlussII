#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.0, 1.0001});
  const auto slope = [&](const tis::Isotropic &model) { return tis::uniaxial_stress(model, lambda).items<double>()[1] / 1e-4; };
  out.writeln("stress at stretch 1 =", tis::uniaxial_stress(tis::neo_hookean(40.0), lambda).reshape({-1}).select(0, 0));
  out.writeln("neo-Hookean slope   =", slope(tis::neo_hookean(40.0)), " expected 3 mu0 =", 3.0 * 40.0);
  out.writeln("Mooney-Rivlin slope =", slope(tis::mooney_rivlin(15.0, 5.0)), " expected 3 mu0 =", 3.0 * 2.0 * 20.0);
  out.writeln("Fung slope          =", slope(tis::fung(20.0, 2.0)), " expected 3 mu0 =", 3.0 * 20.0 * 2.0);
}

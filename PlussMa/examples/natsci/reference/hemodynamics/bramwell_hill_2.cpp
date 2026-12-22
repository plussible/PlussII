#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double e = 0.4e6, h = 1.5e-3, rho = 1060.0, r = 12.5e-3;
  const auto bh = hemo::bramwell_hill(pluss::make_series({std::numbers::pi * r * r}), rho, pluss::make_series({2.0 * std::numbers::pi * r * r * r / (e * h)}));
  const auto mk = hemo::moens_korteweg(e, h, rho, pluss::make_series({r}));
  out.writeln("Bramwell-Hill  =", bh.items<double>());
  out.writeln("Moens-Korteweg =", mk.items<double>());
}

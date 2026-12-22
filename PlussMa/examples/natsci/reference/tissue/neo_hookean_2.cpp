#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto model = tis::neo_hookean(40.0);
  const auto i1 = pluss::make_series({3.0, 4.0, 6.0}), i2 = pluss::make_series({3.0, 4.0, 6.0});
  out.writeln("energy =", model.energy(i1, i2).items<double>());
  out.writeln("w1     =", model.w1(i1, i2).items<double>(), " w2 =", model.w2(i1, i2).items<double>());
}

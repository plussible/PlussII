#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(12));
  const auto q = pluss::make_series({1.3});
  auto small = pluss::make_series({0.7});
  for (int i = 0; i < 10; ++i)
    small = hemo::windkessel_capacitor_step(small, q, 0.1, 0.9, 1.1);
  const auto big = hemo::windkessel_capacitor_step(pluss::make_series({0.7}), q, 1.0, 0.9, 1.1);
  out.writeln("ten steps of 0.1:", small.items<double>());
  out.writeln("one step of 1.0: ", big.items<double>());
}

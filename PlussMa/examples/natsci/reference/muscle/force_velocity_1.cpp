#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto v = pluss::make_series({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("velocity =", v.items<double>());
  out.writeln("factor   =", mus::force_velocity(v).items<double>());
}

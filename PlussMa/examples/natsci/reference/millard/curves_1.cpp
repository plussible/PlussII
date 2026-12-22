#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto c = ml::curves();
  const auto l = pluss::make_series({0.6, 1.0, 1.4});
  out.writeln("active  =", c->active(l).items<double>());
  out.writeln("passive =", c->passive(l.add(0.3)).items<double>());
  out.writeln("force-velocity =", c->force_velocity(pluss::make_series({-0.5, 0.0, 0.5})).items<double>());
}

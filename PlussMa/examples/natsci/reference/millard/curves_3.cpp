#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto standard = ml::curves();
  const auto custom = ml::curves({.min_length = 0.6, .max_length = 1.5}, {.max_eccentric_multiplier = 1.8}, {.strain_at_one_force = 0.5}, {.strain_at_one_force = 0.08});
  const auto l = pluss::make_series({0.7, 1.0, 1.4});
  out.writeln("active   =", standard->active(l).items<double>(), custom->active(l).items<double>());
  out.writeln("eccentric =", standard->force_velocity(pluss::make_series({1.0})).items<double>(), custom->force_velocity(pluss::make_series({1.0})).items<double>());
  out.writeln("passive  =", standard->passive(l.add(0.3)).items<double>(), custom->passive(l.add(0.3)).items<double>());
  out.writeln("tendon length at unit force =", standard->tendon_length_from_force(pluss::make_series({1.0})).items<double>(), custom->tendon_length_from_force(pluss::make_series({1.0})).items<double>());
}

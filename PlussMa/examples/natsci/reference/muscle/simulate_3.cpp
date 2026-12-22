#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p{.max_isometric_force = pluss::make_series({500.0, 1000.0, 2000.0})};
  const auto ones = pluss::make_series({1.0, 1.0, 1.0}), zeros = pluss::make_series({0.0, 0.0, 0.0});
  const auto start = mus::isometric_equilibrium(ones.mul(0.01), ones.mul(0.3), p);
  const auto path = mus::simulate(p, [&](double) { return ones; }, [&](double) { return ones.mul(0.3); }, [&](double) { return zeros; }, ones.mul(0.01), start.norm_tendon_force, 0.0, 0.5, 200);
  out.writeln("final activation =", path.activation.back().items<double>());
  out.writeln("final normalised tendon force =", path.norm_tendon_force.back().items<double>());
}

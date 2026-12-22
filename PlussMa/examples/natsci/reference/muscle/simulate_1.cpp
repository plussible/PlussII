#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const auto one = pluss::make_series({1.0}), zero = pluss::make_series({0.0}), a0 = pluss::make_series({0.01});
  const auto start = mus::isometric_equilibrium(a0, pluss::make_series({0.3}), p);
  const auto path = mus::simulate(p, [&](double) { return one; }, [&](double) { return pluss::make_series({0.3}); }, [&](double) { return zero; }, a0, start.norm_tendon_force, 0.0, 1.0, 400);
  for (std::size_t i : {0, 40, 100, 400})
    out.writeln("t =", path.times[i], " activation =", path.activation[i].items<double>(), " normalised tendon force =", path.norm_tendon_force[i].items<double>());
  const auto steady = mus::isometric_equilibrium(one, pluss::make_series({0.3}), p);
  out.writeln("isometric equilibrium at a = 1 =", steady.norm_tendon_force.items<double>());
}

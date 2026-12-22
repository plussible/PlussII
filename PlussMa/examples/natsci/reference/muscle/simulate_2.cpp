#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
  mus::Params p;
  p.curves = ml::curves();
  const auto length = pluss::make_series({0.3}), zero = pluss::make_series({0.0}), a0 = pluss::make_series({0.1});
  const auto start = mus::isometric_equilibrium(a0, length, p);
  const auto path = mus::simulate(p, [&](double t) { return pluss::make_series({t < 0.3 ? 1.0 : 0.05}); }, [&](double) { return length; }, [&](double) { return zero; }, a0, start.norm_tendon_force, 0.0, 0.8, 400);
  for (std::size_t i : {100, 150, 200, 300, 400})
    out.writeln("t =", path.times[i], " activation =", path.activation[i].items<double>(), " normalised tendon force =", path.norm_tendon_force[i].items<double>());
}

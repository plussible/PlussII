#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace fitting = biology::systems::enzyme_fitting;
namespace enzymes = biology::systems::enzymes;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// four progress curves measured at ten times, generated from Vmax = 0.9 and Km = 1.4 with a little noise (seeded, so the program is repeatable)
static pluss::Series curves(const pluss::Series &t, const pluss::Series &s0, double vmax, double km, double noise) {
  const pluss::Series clean = enzymes::integrated_michaelis_menten(t.unsqueeze(0), s0.unsqueeze(-1), vmax, km);
  return clean.add(pluss::series::randn({clean.size(0), clean.size(1)}, pluss::ScalarType::Float64, 7).mul(noise));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.5, 8.0, 10.0});
  data.initial = vec({0.4, 1.0, 2.5, 6.0});
  data.substrate = curves(data.times, data.initial, 0.9, 1.4, 0.01);
  out.writeln("curves and times            ", std::vector<double>{static_cast<double>(data.substrate.size(0)), static_cast<double>(data.substrate.size(1))});
  out.writeln("starting guess (Vmax, Km) ", fitting::initial_guess(data));

  const auto result = fitting::fit_integrated(data, fitting::initial_guess(data));
  out.writeln("fitted (Vmax, Km)         ", result.fit.beta);
  out.writeln("standard errors           ", result.intervals.standard_error);
  out.writeln("95% lower                 ", result.intervals.lower);
  out.writeln("95% upper                 ", result.intervals.upper);
  out.writeln("converged, iterations     ", result.fit.converged, result.fit.iterations);
  out.writeln("sum of squares            ", result.fit.sse);
}

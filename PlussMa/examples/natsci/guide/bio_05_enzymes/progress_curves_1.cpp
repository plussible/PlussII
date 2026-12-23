#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace enzymes = biology::systems::enzymes;
namespace dynamics = biology::dynamics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // E + S <-> C -> E + P with k1 = 10, k-1 = 5, kcat = 5, a little enzyme (0.05) and substrate 2.0
  const double k1 = 10.0, k_minus = 5.0, kcat = 5.0, e0 = 0.05, s0 = 2.0;
  const double km = (k_minus + kcat) / k1, vmax = kcat * e0;
  const auto times = vec({0.5, 1.0, 2.0, 4.0, 6.0});
  out.writeln("time                                 ", times);
  out.writeln("closed-form substrate (Lambert W)    ", enzymes::integrated_michaelis_menten(times, s0, vmax, km));

  // the full mass-action model, integrated to each of those times
  const auto y0 = vec({s0, e0, 0.0, 0.0});
  const auto rate = enzymes::mass_action_rates(k1, k_minus, kcat);
  // each end time is its own integration from 0, so the times run side by side on the cores
  const auto full = parfor(times, [&](double t) {
    const auto y = dynamics::simulate(rate, y0, 0.0, t, 4000);
    return y.select(-1, 0).add(y.select(-1, 2));   // free substrate plus the substrate held in the complex
  });
  out.writeln("mass-action substrate (free + bound) ", full);
}

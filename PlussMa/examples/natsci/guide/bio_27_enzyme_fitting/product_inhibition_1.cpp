#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace fitting = biology::systems::enzyme_fitting;
namespace enzymes = biology::systems::enzymes;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// Data with competitive product inhibition, generated with Vmax = 1.1, Km = 1.8, Kp = 0.6: dS/dt = -Vmax S / (Km (1 + (S0 - S)/Kp) + S)
static pluss::Series inhibited(const pluss::Series &times, const pluss::Series &s0, double noise) {
  const double vmax = 1.1, km = 1.8, kp = 0.6;
  const auto t = flat(times);
  std::vector<pluss::Series> columns;
  pluss::Series s = s0;
  double now = 0.0;
  for (double next : t) {
    const auto rate = [&](const pluss::Series &x) { return x.mul(-vmax).div(x.sub(s0).neg().div(kp).add(1.0).mul(km).add(x)); };
    s = dynamics::simulate(rate, s, now, next, 200);
    now = next;
    columns.push_back(s.unsqueeze(1));
  }
  const pluss::Series clean = columns[0].unite(std::vector<pluss::Series>(columns.begin() + 1, columns.end()), 1);
  return clean.add(pluss::series::randn({clean.size(0), clean.size(1)}, pluss::ScalarType::Float64, 11).mul(noise));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.5, 8.0, 10.0});
  data.initial = vec({0.4, 1.0, 2.5, 6.0});
  data.substrate = inhibited(data.times, data.initial, 0.01);

  const auto guess = fitting::initial_guess(data, true);
  out.writeln("starting guess (Vmax, Km, Kp) ", flat(guess));
  const auto result = fitting::fit_product_inhibition(data, guess);
  out.writeln("fitted (Vmax, Km, Kp)         ", flat(result.fit.beta));
  out.writeln("standard errors               ", flat(result.intervals.standard_error));
  out.writeln("95% interval, lower           ", flat(result.intervals.lower));
  out.writeln("95% interval, upper           ", flat(result.intervals.upper));
  out.writeln("converged                     ", flat(result.fit.converged));
  out.writeln("sum of squares                ", flat(result.fit.sse));
}

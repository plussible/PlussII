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

static pluss::Series inhibited(const pluss::Series &times, const pluss::Series &s0, double noise, std::uint64_t seed) {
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
  return clean.add(pluss::series::randn({clean.size(0), clean.size(1)}, pluss::ScalarType::Float64, seed).mul(noise));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.5, 8.0, 10.0});
  data.initial = vec({0.4, 1.0, 2.5, 6.0});
  data.substrate = inhibited(data.times, data.initial, 0.01, 11);
  // the same data fitted from three different starting guesses, one call each
  const std::vector<std::vector<double>> guesses = {{1.0, 2.0, 1.0}, {5.0, 0.2, 20.0}, {1.0, 2.0, 0.0}};
  for (const auto &g : guesses) {
    try {
      const auto r = fitting::fit_product_inhibition(data, vec(g).reshape({1, 3}));
      out.writeln("guess ", g, " -> ", flat(r.fit.beta.slice(1, 0, 2, 1)), " (Vmax, Km) converged ", flat(r.fit.converged), " sum of squares ", flat(r.fit.sse), " standard errors ", flat(r.intervals.standard_error));
    } catch (const pluss::Error &e) {
      out.writeln("guess ", g, " -> ", e.message());
    }
  }
}

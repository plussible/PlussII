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

static pluss::Series curves(const pluss::Series &t, const pluss::Series &s0, double vmax, double km, double noise) {
  std::vector<pluss::Series> rows;
  for (std::int64_t i = 0; i < s0.numel(); ++i)
    rows.push_back(enzymes::integrated_michaelis_menten(t, s0.select(0, i), vec({vmax}), vec({km})).unsqueeze(0));
  const pluss::Series clean = rows[0].unite(std::vector<pluss::Series>(rows.begin() + 1, rows.end()), 0);
  return clean.add(pluss::series::randn({clean.size(0), clean.size(1)}, pluss::ScalarType::Float64, 7).mul(noise));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.5, 8.0, 10.0});
  data.initial = vec({0.4, 1.0, 2.5, 6.0});
  data.substrate = curves(data.times, data.initial, 0.9, 1.4, 0.01);
  const auto all = fitting::fit_integrated(data, fitting::initial_guess(data));
  // keep only the curve that starts at 6.0
  fitting::ProgressData single;
  single.times = data.times;
  single.initial = data.initial.slice(0, 3, 4, 1);
  single.substrate = data.substrate.slice(0, 3, 4, 1);
  const auto one = fitting::fit_integrated(single, fitting::initial_guess(single));
  out.writeln("all four curves: (Vmax, Km)  ", flat(all.fit.beta));
  out.writeln("                 standard errors ", flat(all.intervals.standard_error));
  out.writeln("one curve:       (Vmax, Km)  ", flat(one.fit.beta));
  out.writeln("                 standard errors ", flat(one.intervals.standard_error));
  out.writeln("ratio of the Km standard errors ", std::vector<double>{flat(one.intervals.standard_error)[1] / flat(all.intervals.standard_error)[1]});
}

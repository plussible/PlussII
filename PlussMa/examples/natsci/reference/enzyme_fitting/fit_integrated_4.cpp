#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // progress curves of an enzyme with Vmax = 2 and Km = 5: four starting concentrations, ten observation times, noise of 0.02
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 11, 1, pluss::ScalarType::Float64).mul(0.5);
  const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
  const ef::ProgressData data{.times = times, .substrate = clean.add(pluss::series::randn({4, 10}, pluss::ScalarType::Float64, 11).mul(0.02)), .initial = initial};
  const ef::ProgressData exact{.times = times, .substrate = clean, .initial = initial};
  est::Options few;
  few.max_iterations = 2;
  const auto early = ef::fit_integrated(data, pluss::make_series({0.5, 1.0}).reshape({1, 2}), few);
  const auto full = ef::fit_integrated(data, pluss::make_series({0.5, 1.0}).reshape({1, 2}));
  out.writeln("two iterations: converged =", early.fit.converged.items<double>(), " Vmax, Km =", early.fit.beta.reshape({2}).items<double>());
  out.writeln("default:        converged =", full.fit.converged.items<double>(), " Vmax, Km =", full.fit.beta.reshape({2}).items<double>());
}

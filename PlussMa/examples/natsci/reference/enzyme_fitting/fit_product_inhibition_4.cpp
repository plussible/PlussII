#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
  namespace est = pluss::subsp::natsci::common::estimation;
  // substrate curves of an enzyme with Vmax = 2, Km = 5 and a product-inhibition constant Kp = 3, integrated from each starting concentration
  const auto initial = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto times = pluss::series::arange(1, 9, 1, pluss::ScalarType::Float64).mul(0.75);
  const auto rate = [&](const pluss::Series &s) { return s.mul(2.0).div(s.mul(-1.0).add(initial).div(3.0).add(1.0).mul(5.0).add(s)).neg(); };
  std::vector<pluss::Series> columns;
  for (double t : times.items<double>())
    columns.push_back(pluss::subsp::natsci::common::dynamics::simulate(rate, initial, 0.0, t, 400));
  const ef::ProgressData data{.times = times, .substrate = pluss::series::pile(columns, -1), .initial = initial};
  const auto coarse = ef::fit_product_inhibition(data, ef::initial_guess(data, true), 5);
  const auto fine = ef::fit_product_inhibition(data, ef::initial_guess(data, true), 40);
  const auto truth = pluss::make_series({2.0, 5.0, 3.0});
  out.writeln("error of the constants, 5 steps  =", coarse.fit.beta.reshape({3}).sub(truth).abs().items<double>());
  out.writeln("error of the constants, 40 steps =", fine.fit.beta.reshape({3}).sub(truth).abs().items<double>());
}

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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 2.0});
  data.initial = vec({1.0, 3.0});
  data.substrate = pluss::series::make({{0.8, 0.7, 0.55}, {2.6, 2.3, 1.9}}).to(pluss::ScalarType::Float64);
  // one observation per parameter is not enough for an interval: two curves of one time each, two parameters
  fitting::ProgressData thin;
  thin.times = vec({1.0});
  thin.initial = data.initial;
  thin.substrate = vec({0.7, 2.3}).reshape({2, 1});
  try {
    fitting::fit_integrated(thin, vec({1.0, 1.0}).reshape({1, 2}));
  } catch (const pluss::Error &e) {
    out.writeln("two observations, two parameters: ", e.message());
  }
  // a guess with one value too few for the product-inhibition model
  try {
    fitting::fit_product_inhibition(data, vec({1.0, 1.0}).reshape({1, 2}));
  } catch (const pluss::Error &e) {
    out.writeln("guess of the wrong width: ", e.message());
  }
  // a measured substrate table whose rows do not match the list of starting concentrations
  fitting::ProgressData bad = data;
  bad.initial = vec({1.0, 3.0, 5.0});
  try {
    fitting::fit_integrated(bad, vec({1.0, 1.0}).reshape({1, 2}));
  } catch (const pluss::Error &e) {
    out.writeln("three starting levels, two curves: ", e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace units = common::units;
using pluss::Series;
static std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the value stays on the autodiff tape: differentiate a propagated result with respect to the raw reading
  auto raw = pluss::series::make({3.0, 4.0});
  raw.tracks_slope_(true);
  using Lengths = common::SeriesQuantity<common::Length>;
  const common::Measurement<common::Length, Series> x(Lengths::from_si(raw), Lengths::from_si(pluss::series::make({0.3, 0.4})));
  const common::Measurement<common::Length, Series> y(Lengths::from_si(pluss::series::make({1.0, 2.0})), Lengths::from_si(pluss::series::make({0.4, 0.3})));
  const auto sum = x + y;
  out.writeln("sum = ", flat(sum.value().si_value()), " +- ", flat(sum.standard_uncertainty().si_value()));
  sum.value().si_value().sum().reverse();
  out.writeln("d(sum of values)/d(raw reading) = ", flat(raw.sensitivity()));
}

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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // five readings of a lab bench at once: a length measured with a different uncertainty at each position
  using Lengths = common::SeriesQuantity<common::Length>;
  const common::Measurement<common::Length, Series> a(Lengths::from_si(pluss::series::make({1.0, 2.0, 3.0, 4.0, 5.0})), Lengths::from_si(pluss::series::make({0.1, 0.1, 0.2, 0.2, 0.3})));
  const common::Measurement<common::Length, Series> b(Lengths::from_si(pluss::series::make({0.5, 0.5, 0.5, 0.5, 0.5})), Lengths::from_si(pluss::series::make({0.1, 0.2, 0.1, 0.2, 0.1})));
  const auto sum = a + b;
  const auto diff = a - b;
  out.writeln("a + b      = ", flat(sum.value().si_value()), " +- ", flat(sum.standard_uncertainty().si_value()));
  out.writeln("a - b      = ", flat(diff.value().si_value()), " +- ", flat(diff.standard_uncertainty().si_value()));
  const auto area = a * b;
  out.writeln("a * b      = ", flat(area.value().si_value()), " +- ", flat(area.standard_uncertainty().si_value()), " m^2");
  out.writeln("relative   = ", flat(a.relative_standard_uncertainty()));
}

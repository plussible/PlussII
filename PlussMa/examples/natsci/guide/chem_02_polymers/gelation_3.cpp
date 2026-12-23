#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace step_growth = chemistry::step_growth;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // branched products from a monomer with f = 3, 4, 6 reactive groups: the gel point and the average sizes just before it
  // the averages are valid up to the gel point: evaluate at 50%, 80% and 95% of it
  for (double f : {3.0, 4.0, 6.0}) {
    const double gel = flat(step_growth::afb_critical_conversion(f, vec({0.0})))[0];
    const auto p = vec({0.5 * gel, 0.8 * gel, 0.95 * gel});
    out.writeln("functionality ", f, ": gel point at p = ", gel);
    out.writeln("    conversion               ", flat(p));
    out.writeln("    number-average size      ", flat(step_growth::afb_number_average(p, f)));
    out.writeln("    weight-average size      ", flat(step_growth::afb_weight_average(p, f)));
  }
}

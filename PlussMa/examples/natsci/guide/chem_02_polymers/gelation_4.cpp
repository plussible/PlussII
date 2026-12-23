#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace step_growth = chemistry::step_growth;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the branched-product averages hold only up to the gel point; past it they no longer describe a finite size
  const double f = 3.0;
  const double gel = (step_growth::afb_critical_conversion(f, vec({0.0}))).reshape({-1}).select(0, 0).item<double>();
  const auto p = vec({0.9 * gel, 0.99 * gel, 1.01 * gel, 1.2 * gel});
  out.writeln("gel point ", gel);
  out.writeln("conversion            ", p);
  out.writeln("weight-average size   ", step_growth::afb_weight_average(p, f));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // mean activity coefficient of a 1:1 salt (z+ = 1, z- = -1) and of a 2:1 salt (z+ = 2, z- = -1)
  const auto ionic = vec({0.01, 0.05, 0.1, 0.3});
  out.writeln("ionic strength     ", flat(ionic));
  out.writeln("1:1 salt           ", flat(ec::mean_activity_davies(ionic, 1.0, -1.0)));
  out.writeln("2:1 salt           ", flat(ec::mean_activity_davies(ionic, 2.0, -1.0)));
  // effect on a cell potential: Ag+ at 0.001 and 0.1 mol/kg, activity replaces concentration in the Nernst quotient
  const auto m = vec({0.001, 0.1});
  const auto gam = ec::mean_activity_davies(m, 1.0, -1.0);
  const auto t = vec({298.15, 298.15});
  out.writeln("potential (V), ideal    ", flat(ec::nernst(vec({0.80, 0.80}), t, 1.0, m.reciprocal())));
  out.writeln("potential (V), activity ", flat(ec::nernst(vec({0.80, 0.80}), t, 1.0, m.mul(gam).reciprocal())));
}

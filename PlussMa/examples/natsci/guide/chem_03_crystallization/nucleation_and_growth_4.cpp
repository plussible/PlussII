#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace crystallization = chemistry::crystallization;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // nucleation theory is for a supersaturated solution, S > 1; at S = 1 or below there is nothing to nucleate
  for (double s : {0.8, 1.0, 1.2}) {
    try {
      out.writeln("S = ", s, ": critical radius (nm) ", flat(crystallization::critical_radius(vec({s}), 0.03, 3.0e-29, 298.0).mul(1e9)),
                  ", log10 nucleation rate ", flat(crystallization::nucleation_rate(vec({s}), 1.0e30, 0.03, 3.0e-29, 298.0).log10()));
    } catch (const pluss::Error &e) {
      out.writeln("S = ", s, ": ", e.message());
    }
  }
}

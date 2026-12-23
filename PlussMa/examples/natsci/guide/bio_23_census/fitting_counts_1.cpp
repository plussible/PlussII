#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace population = biology::population;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace pva = population::count_pva;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // twenty-five annual counts of a bird population
  const auto counts = vec({200, 198, 215, 213, 209, 191, 190, 221, 238, 275, 289, 309, 322, 269, 304, 330, 357, 298, 246, 226, 218, 230, 234, 254, 240});
  const auto fit = pva::fit(counts);
  out.writeln("drift of ln N per year        mu     = ", fit.parameters.mu, "");
  out.writeln("process variance              sigma2 = ", fit.parameters.sigma2);
  out.writeln("observation-error variance    eta2   = ", fit.parameters.eta2);
  out.writeln("log likelihood = ", fit.loglik, ", converged = ", fit.converged ? "yes" : "no");
  out.writeln("estimated current abundance: exp(", fit.filtered_mean, ") = ", std::exp(fit.filtered_mean));
}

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
  try { (void)pva::fit(vec({200, 198})); } catch (const pluss::Error &e) { out.writeln("two counts:  ", e.message()); }
  try { (void)pva::fit(vec({200, 0, 215, 213, 209, 191})); } catch (const pluss::Error &e) { out.writeln("a zero count: ", e.message()); }
  // counts are not logs: the model works with ln N itself, so give it the counts, not their logarithms
  const auto counts = vec({200, 198, 215, 213, 209, 191, 190, 221, 238, 275, 289, 309, 322, 269, 304, 330, 357, 298, 246, 226, 218, 230, 234, 254, 240});
  const auto fit = pva::fit(counts);
  out.writeln("estimated current abundance from the counts:    ", std::exp(fit.filtered_mean));
  const auto bad = pva::fit(counts.log());
  out.writeln("estimated current abundance from log counts:    ", std::exp(bad.filtered_mean), ", converged = ", bad.converged ? "yes" : "no");
  // a short series, with a likelihood that is flat in the drift: ten counts
  const auto short_fit = pva::fit(vec({200, 198, 215, 213, 209, 191, 190, 221, 238, 275}));
  out.writeln("ten counts: drift ", short_fit.parameters.mu, ", ultimate risk of falling below 100 ", pva::ultimate_extinction_risk(short_fit, 100.0));
  out.writeln("25 counts:  drift ", fit.parameters.mu, ", ultimate risk of falling below 100 ", pva::ultimate_extinction_risk(fit, 100.0));
}

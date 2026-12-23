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
  const auto counts = vec({200, 198, 215, 213, 209, 191, 190, 221, 238, 275, 289, 309, 322, 269, 304, 330, 357, 298, 246, 226, 218, 230, 234, 254, 240});
  const auto fit = pva::fit(counts);
  // risk of falling below 150 or 200 within 10, 25, 50 and 100 years, and in the long run
  const auto horizons = vec({10.0, 25.0, 50.0, 100.0});
  for (double threshold : {150.0, 200.0, 230.0, 260.0})
    out.writeln("threshold ", threshold, ": risk by 10, 25, 50, 100 years = ", flat(pva::extinction_risk(fit, threshold, horizons)), ", ultimate risk ", pva::ultimate_extinction_risk(fit, threshold));
}

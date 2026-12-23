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
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const auto counts = vec({200, 198, 215, 213, 209, 191, 190, 221, 238, 275, 289, 309, 322, 269, 304, 330, 357, 298, 246, 226, 218, 230, 234, 254, 240});
  const auto fit = pva::fit(counts);
  // the likelihood as the drift varies, with the other two parameters held at their estimates: the drift is only weakly determined
  for (double mu : {-0.02, 0.0, 0.01, 0.02, 0.04}) {
    pva::Parameters q = fit.parameters; q.mu = mu;
    out.writeln("mu = ", mu, ": log likelihood ", pva::loglik(counts, q), " (best ", fit.loglik, ")");
  }
  // the smoothed abundance, which removes the observation error, at the first and last five census times
  const auto smooth = flat(fit.smoothed_mean);
  std::vector<double> first, last;
  for (int i = 0; i < 5; ++i) first.push_back(std::exp(smooth[i]));
  for (std::size_t i = smooth.size() - 5; i < smooth.size(); ++i) last.push_back(std::exp(smooth[i]));
  out.writeln("smoothed abundance, first five after the first census: ", first);
  out.writeln("smoothed abundance, last five: ", last);
}

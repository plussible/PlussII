#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the pair correlation tau sets the kind of interaction: tau = 0 random, tau < 0 predator-prey (what helps one hurts the other), tau > 0 competition or mutualism.
  // For the same strength of interaction (sigma sqrt(S C) = 0.8 d) the stability differs
  const std::int64_t species = 60, lanes = 400;
  const double sigma = 0.8 / std::sqrt(60.0);
  for (double tau : {-0.9, -2.0 / M_PI, 0.0, 2.0 / M_PI, 0.9}) {
    const auto m = community::random_community(species, lanes, sigma, 1.0, tau, 1.0, 33);
    const auto abscissa = community::spectral_abscissa(m);
    out.writeln("tau = ", std::vector<double>{tau}, "  predicted edge ", std::vector<double>{community::predicted_abscissa(species, sigma, 1.0, tau, 1.0)},
                "  mean edge ", std::vector<double>{abscissa.mean().item<double>()}, "  stable fraction ", std::vector<double>{abscissa.lt(0.0).to(pluss::ScalarType::Float64).mean().item<double>()});
  }
}

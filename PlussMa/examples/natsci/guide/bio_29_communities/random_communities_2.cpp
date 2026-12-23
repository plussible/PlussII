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
  // 400 communities of 60 species at once, each with interactions of standard deviation sigma and every pair connected (connectance 1).
  // d = 1: the community is stable when the real part of every eigenvalue is negative. May's rule: stable when sigma sqrt(S C) < d
  const std::int64_t species = 60, lanes = 400;
  for (double sigma : {0.05, 0.10, 0.13, 0.16, 0.25}) {
    const auto m = community::random_community(species, lanes, sigma, 1.0, 0.0, 1.0, 21);
    const auto abscissa = community::spectral_abscissa(m);
    const double predicted = community::predicted_abscissa(species, sigma, 1.0, 0.0, 1.0);
    out.writeln("sigma sqrt(S C) = ", std::vector<double>{sigma * std::sqrt(static_cast<double>(species))},
                "  predicted edge ", std::vector<double>{predicted},
                "  mean edge ", std::vector<double>{abscissa.mean().item<double>()},
                "  stable fraction ", std::vector<double>{abscissa.lt(0.0).to(pluss::ScalarType::Float64).mean().item<double>()});
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace demography = biology::population::demography;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series cube(std::vector<double> v, std::vector<std::int64_t> shape) { return pluss::make_series(v, shape).to(pluss::ScalarType::Float64); }
// two environments for a two-stage population (juveniles, adults): a good year and a bad year
static demography::Environment years(const std::vector<double> &prob, bool markov, double stay) {
  const auto matrices = cube({0.3, 2.0, 0.4, 0.8,     0.2, 0.5, 0.3, 0.6}, {2, 2, 2});
  demography::Environment env;
  env.matrices = matrices;
  env.prob = vec(prob);
  if (markov) env.transition = cube({stay, 1.0 - stay, 1.0 - stay, stay}, {2, 2});
  return env;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto env = years({0.5, 0.5}, false, 0.0);
  const auto mean = env.matrices.mul(env.prob.unsqueeze(-1).unsqueeze(-1)).sum(0, false);
  const auto approx = demography::tuljapurkar(env.matrices, env.prob);
  out.writeln("ln lambda of the average matrix        = ", (approx.log_lambda_mean).reshape({-1}).select(0, 0).item<double>());
  out.writeln("variance term tau^2                    = ", (approx.tau2).reshape({-1}).select(0, 0).item<double>());
  out.writeln("small-noise ln lambda_s (Tuljapurkar)  = ", (approx.log_lambda_s).reshape({-1}).select(0, 0).item<double>());
  const auto sim = demography::simulate_growth(env, 2000, 400, 7);
  out.writeln("simulated ln lambda_s                  = ", sim.mean, " +- ", sim.standard_error, " (400 replicates of 2000 years)");
  out.writeln("growth rate of the good year alone     = ", (demography::spectral_radius(env.matrices.select(0, 0))).reshape({-1}).select(0, 0).item<double>(), ", bad year alone = ", (demography::spectral_radius(env.matrices.select(0, 1))).reshape({-1}).select(0, 0).item<double>());
}

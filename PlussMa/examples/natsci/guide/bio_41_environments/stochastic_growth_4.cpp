#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace demography = biology::population::demography;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series cube(std::vector<double> v, std::vector<std::int64_t> shape) { return pluss::make_series(v, shape).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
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
  // the small-noise formula is only exact for years that differ little; make the two years differ strongly and compare with simulation
  for (double gap : {0.2, 1.0, 3.0}) {
    const auto matrices = cube({0.5 + gap * 0.3, 1.4 + gap * 0.6, 0.45, 0.7,     std::max(0.0, 0.5 - gap * 0.3), std::max(0.0, 1.4 - gap * 0.6), 0.45, 0.7}, {2, 2, 2});
    demography::Environment env; env.matrices = matrices; env.prob = vec({0.5, 0.5});
    const auto approx = demography::tuljapurkar(matrices, env.prob);
    const auto sim = demography::simulate_growth(env, 2000, 400, 5);
    out.writeln("year-to-year contrast ", gap, ": small-noise ", flat(approx.log_lambda_s)[0], ", simulated ", sim.mean, " +- ", sim.standard_error);
  }
}

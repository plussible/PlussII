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
  // good and bad years each occur half the time; what changes is whether a year tends to be followed by the same kind of year
  for (double stay : {0.1, 0.5, 0.9}) {
    const auto env = years({0.5, 0.5}, true, stay);
    const auto sim = demography::simulate_growth(env, 2000, 400, 11);
    out.writeln("probability the next year is the same kind = ", stay, ": ln lambda_s = ", sim.mean, " +- ", sim.standard_error);
  }
}

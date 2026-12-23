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
  // risk: simulate 2000 populations from 10 juveniles and 10 adults and ask how many have dropped to 5 animals or fewer by year t
  const auto env = years({0.5, 0.5}, false, 0.0);
  const auto paths = demography::simulate_paths(env, vec({10.0, 10.0}), 50, 2000, 3);
  const auto risk = demography::quasi_extinction_probability(paths, 5.0);
  for (int t : {0, 10, 20, 30, 40, 50}) out.writeln("year ", t, ": probability of having fallen to 5 or fewer = ", flat(risk)[t]);
  const auto last = flat(paths.select(1, 50));
  std::vector<double> sorted = last; std::sort(sorted.begin(), sorted.end());
  out.writeln("total size in year 50: median ", sorted[sorted.size() / 2], ", 10th percentile ", sorted[sorted.size() / 10], ", 90th percentile ", sorted[9 * sorted.size() / 10]);
}

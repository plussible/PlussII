#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace epi = biology::epidemiology;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // SEIR: infected people are not infectious for an average of 1/sigma = 4 days (exposed), then recover at gamma = 0.2 per day
  const double beta = 0.6, sigma = 0.25, gamma = 0.2, mu = 0.0;
  out.writeln("basic reproduction number R0 = ", flat(epi::seir_r0(vec({beta}), vec({sigma}), vec({gamma}), vec({mu}))));
  const auto rate = [&](const pluss::Series &x) { return epi::seir_rate(x, beta, sigma, gamma); };
  const auto start = vec({0.99, 0.0, 0.01, 0.0});   // (S, E, I, R)
  for (double t : {20.0, 40.0, 60.0, 150.0}) out.writeln("day ", t, ": (S, E, I, R) = ", flat(dynamics::simulate(rate, start, 0.0, t, 6000)));
}

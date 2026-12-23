#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace birth_death = population::birth_death;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a population of 500 with a threshold of 50 (so x_d = ln 10), growth rate mu and variability sigma^2 per year
  const auto x_d = vec({std::log(10.0)});
  for (double mu : {0.0, 0.02, -0.02}) {
    const auto horizons = vec({10.0, 25.0, 50.0, 100.0});
    out.writeln("mu = ", mu, ": risk by 10, 25, 50, 100 years = ",
                flat(birth_death::quasi_extinction_cdf(vec({mu, mu, mu, mu}), vec({0.04, 0.04, 0.04, 0.04}), vec({std::log(10.0), std::log(10.0), std::log(10.0), std::log(10.0)}), horizons)),
                ", ultimate = ", flat(birth_death::ultimate_quasi_extinction(vec({mu}), vec({0.04}), x_d)));
  }
}

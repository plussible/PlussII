#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace bd = biology::population::birth_death;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // size 0 is absorbing: a birth rate entered for an empty population is not used, so immigration cannot be modelled this way
  for (double immigration : {0.0, 0.05}) {
    std::vector<double> births, deaths;
    for (int n = 0; n <= 20; ++n) {
      births.push_back(n == 20 ? 0.0 : (n == 0 ? immigration : 0.6 * n));
      deaths.push_back(0.5 * n);
    }
    const auto tau = flat(bd::mean_time_to_extinction(bd::generator(vec(births), vec(deaths))));
    out.writeln("birth rate at size 0 = ", immigration, ": ", tau.size(), " values, from 1 animal ", tau[0], ", from 20 animals ", tau[19]);
  }
  // a risk from a single threshold: the horizon must be positive
  try {
    (void)bd::quasi_extinction_cdf(vec({0.0}), vec({0.04}), vec({2.3}), vec({-5.0}));
  } catch (const pluss::Error &e) {
    out.writeln("negative horizon: ", e.message());
  }
}

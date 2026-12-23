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
    const auto size = pluss::series::arange(0, 21, 1, pluss::ScalarType::Float64);
    const auto births = pluss::series::where(size.eq(20.0), size.mul(0.0), pluss::series::where(size.eq(0.0), size.mul(0.0).add(immigration), size.mul(0.6)));
    const auto tau = flat(bd::mean_time_to_extinction(bd::generator(births, size.mul(0.5))));
    out.writeln("birth rate at size 0 = ", immigration, ": ", tau.size(), " values, from 1 animal ", tau[0], ", from 20 animals ", tau[19]);
  }
  // a risk from a single threshold: the horizon must be positive
  try {
    (void)bd::quasi_extinction_cdf(vec({0.0}), vec({0.04}), vec({2.3}), vec({-5.0}));
  } catch (const pluss::Error &e) {
    out.writeln("negative horizon: ", e.message());
  }
}

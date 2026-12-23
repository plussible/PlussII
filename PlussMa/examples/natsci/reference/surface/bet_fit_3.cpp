#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto x = pluss::series::make({0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9});
  const auto q = chemistry::surface::bet(x, 50.0, 4.0).mul(2.0);
  const auto fit = chemistry::surface::bet_fit(x, q);
  out.writeln("monolayer =", fit.monolayer.item<double>(), " c =", fit.c.item<double>(), " R^2 =", fit.r_squared.item<double>());
}

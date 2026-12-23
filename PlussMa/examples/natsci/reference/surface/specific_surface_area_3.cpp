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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto x = pluss::series::make({0.05, 0.1, 0.15, 0.2, 0.25, 0.3});
  const auto q = chemistry::surface::bet(x, 80.0).mul(3.2);
  const auto fit = chemistry::surface::bet_fit(x, q);
  const auto area = chemistry::surface::specific_surface_area(fit.monolayer, 0.162e-18);
  out.writeln("monolayer =", fit.monolayer.item<double>(), " area per gram =", area.item<double>() / 1000.0);
}

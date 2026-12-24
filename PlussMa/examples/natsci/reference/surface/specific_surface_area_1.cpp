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
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto area = chemistry::surface::specific_surface_area(pluss::series::make({2.0}), 0.162e-18);
  out.writeln("area (m^2/kg) =", area.reshape({-1}).select(0, 0), " per gram =", area.reshape({-1}).select(0, 0).item<double>() / 1000.0);
}

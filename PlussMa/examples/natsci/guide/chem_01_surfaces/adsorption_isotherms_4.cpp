#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace surface = chemistry::surface;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // type-I data (a Langmuir isotherm, K = 50, capacity 2) analysed with the BET fit: the answer depends on the range of relative pressure you hand it
  const auto x = vec({0.05, 0.10, 0.15, 0.20, 0.25, 0.30, 0.50, 0.70, 0.90});
  const auto q = surface::langmuir(x, 50.0).mul(2.0);
  const auto low_x = vec({0.05, 0.10, 0.15, 0.20, 0.25, 0.30});
  const auto low = surface::bet_fit(low_x, surface::langmuir(low_x, 50.0).mul(2.0));
  const auto wide = surface::bet_fit(x, q);
  out.writeln("range 0.05 to 0.30: monolayer ", low.monolayer, ", C ", low.c, ", R^2 ", low.r_squared);
  out.writeln("range 0.05 to 0.90: monolayer ", wide.monolayer, ", C ", wide.c, ", R^2 ", wide.r_squared);
}

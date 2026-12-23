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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n = pluss::series::make({1.0, 2.0, 4.0});
  const auto half = pluss::series::full({3}, 0.25, f64);
  const auto high = pluss::series::full({3}, 1e6, f64);
  out.writeln("loading at P = 1/K =", flat(chemistry::surface::sips(half, 5.0, 4.0, n)));
  out.writeln("loading at 1e6 =", flat(chemistry::surface::sips(high, 5.0, 4.0, n)));
}

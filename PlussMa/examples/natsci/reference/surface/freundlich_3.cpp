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
  const auto p = pluss::series::full({3}, 8.0, f64);
  const auto n = pluss::series::make({1.0, 2.0, 3.0});
  out.writeln("loading =", flat(chemistry::surface::freundlich(p, 1.0, n)));
  out.writeln("exact   =", std::pow(8.0, 1.0), std::pow(8.0, 0.5), std::pow(8.0, 1.0 / 3.0));
}

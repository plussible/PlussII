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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto p = pluss::series::make({1e-6, 1e-5});
  const auto q = chemistry::surface::sips(p, 5.0, 4.0, 2.0);
  const auto f = chemistry::surface::freundlich(p, 5.0 * std::pow(4.0, 0.5), 2.0);
  out.writeln("Sips =", flat(q), " Freundlich =", flat(f));
}

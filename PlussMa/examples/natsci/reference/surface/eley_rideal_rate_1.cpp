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
  const auto pa = pluss::series::full({3}, 1.0, f64);
  const auto pb = pluss::series::make({1.0, 2.0, 4.0});
  out.writeln("rate =", flat(chemistry::surface::eley_rideal_rate(pa, pb, 1.0, 1.0)));
}

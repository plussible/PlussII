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
  const auto pa = pluss::series::make({0.25, 100.0, 1e6});
  const auto pb = pluss::series::full({3}, 2.0, f64);
  out.writeln("rate =", flat(chemistry::surface::eley_rideal_rate(pa, pb, 4.0, 3.0)), " k P_B = 6, half = 3");
}

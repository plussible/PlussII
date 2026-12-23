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
  const auto p = pluss::series::make({0.1, 0.5, 2.0});
  out.writeln("Sips    =", flat(chemistry::surface::sips(p, 3.0, 2.0, 1.0)));
  out.writeln("3 theta =", flat(chemistry::surface::langmuir(p, 2.0).mul(3.0)));
}

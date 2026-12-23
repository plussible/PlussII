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
  const auto p = pluss::series::make({0.1, 0.5, 2.0}).reshape({3, 1});
  const auto k = pluss::series::make({2.0});
  const auto both = chemistry::surface::langmuir_competitive(p, k).reshape({3});
  const auto one = chemistry::surface::langmuir(p.reshape({3}), 2.0);
  out.writeln("competitive =", flat(both));
  out.writeln("Langmuir    =", flat(one));
}

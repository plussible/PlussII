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
  const auto x = pluss::series::make({0.05, 0.1, 0.15, 0.2, 0.25, 0.3});
  const auto first = chemistry::surface::bet(x, 30.0).mul(1.5).unsqueeze(0);
  const auto second = chemistry::surface::bet(x, 120.0).mul(4.0).unsqueeze(0);
  const auto q = first.unite(std::vector<pluss::Series>{second}, 0);
  const auto fit = chemistry::surface::bet_fit(x.unsqueeze(0).expand({2, 6}, true), q);
  out.writeln("monolayer =", flat(fit.monolayer), " c =", flat(fit.c));
}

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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto t = pluss::series::make({400.0, 500.0, 600.0});
  const auto k_rate = t.mul(gas_constant).reciprocal().mul(-50000.0).exp().mul(1e6);
  const auto pa = pluss::series::full({3}, 1.0, f64), pb = pluss::series::full({3}, 2.0, f64);
  const auto rate = chemistry::surface::langmuir_hinshelwood_rate(pa, pb, 2.0, 0.5, k_rate);
  const auto theta = chemistry::surface::langmuir_competitive(pa.unsqueeze(-1).unite(std::vector<pluss::Series>{pb.unsqueeze(-1)}, -1), pluss::series::make({2.0, 0.5}));
  out.writeln("rate =", flat(rate));
  out.writeln("k theta_A theta_B =", flat(k_rate.mul(theta.select(1, 0)).mul(theta.select(1, 1))));
}

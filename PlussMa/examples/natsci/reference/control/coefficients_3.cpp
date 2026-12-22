#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const auto rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto elasticity = pluss::make_series({-0.5, 0.0,   2.0, -1.0,   0.0, 1.5}).reshape({3, 2});
  const auto none = pluss::series::undefined();
  const auto c = ctl::coefficients(stoich, elasticity);
  const double j = 24.0 / 17.0;
  const auto v = pluss::make_series({j, j, j});
  const double predicted = c.flux.select(0, 2).select(0, 2).item<double>();
  const double delta = 1e-4;
  const auto perturbed = [&](const pluss::Series &x) { return rates(x).mul(pluss::make_series({1.0, 1.0, 1.0 + delta})); };
  const auto s = ctl::steady_state(perturbed, stoich, pluss::make_series({1.0, 1.0}), none, none);
  const double flux = 1.5 * (1.0 + delta) * s.state.items<double>()[1];
  out.writeln("coefficient of R3 over J =", predicted, " from the perturbation =", (flux / j - 1.0) / delta);
}

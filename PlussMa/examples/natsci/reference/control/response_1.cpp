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
  const auto dv = pluss::make_series({0.0, 0.0, 16.0 / 17.0}).reshape({3, 1});
  out.writeln("flux response =", ctl::response(c.flux, dv).select(0, 0).items<double>());
  const double h = 1e-5;
  const auto shifted = [&](const pluss::Series &x) { return pluss::series::pile({x.select(-1, 0).mul(-0.5).add(2.0), x.select(-1, 0).mul(2.0).sub(x.select(-1, 1)), x.select(-1, 1).mul(1.5 + h)}, -1); };
  const auto s = ctl::steady_state(shifted, stoich, pluss::make_series({1.0, 1.0}), none, none);
  out.writeln("finite difference =", (s.state.items<double>()[1] * (1.5 + h) - 1.5 * (16.0 / 17.0)) / h);
}

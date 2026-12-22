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
  const auto v = pluss::make_series({j, j, j}), x = pluss::make_series({1.1764705882352942, 0.9411764705882353});
  const auto scaled = c.concentration.mul(v.unsqueeze(0)).div(x.unsqueeze(-1));
  out.writeln("scaled S1 =", scaled.select(0, 0).items<double>(), " sum =", scaled.select(0, 0).sum().item<double>());
  out.writeln("scaled S2 =", scaled.select(0, 1).items<double>(), " sum =", scaled.select(0, 1).sum().item<double>());
}

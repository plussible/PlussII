#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // X0 -> S1 <-> S2 -> : v1 = 1.0 X0 - 0.5 S1, v2 = 2 S1 - 1 S2, v3 = 1.5 S2, with X0 = 2 held fixed
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const ctl::RateFn rates = [](const pluss::Series &x) {
    const auto s1 = x.select(-1, 0), s2 = x.select(-1, 1);
    return pluss::series::pile({s1.mul(-0.5).add(2.0), s1.mul(2.0).sub(s2), s2.mul(1.5)}, -1);
  };
  const auto starts = pluss::make_series({0.1, 0.1,   1.0, 1.0,   10.0, 5.0}).reshape({3, 2});
  const auto s = ctl::steady_state(rates, stoich, starts, pluss::series::undefined(), pluss::series::undefined());
  out.writeln("start S1 =", starts.select(1, 0).items<double>());
  out.writeln("final S1 =", s.state.select(1, 0).items<double>(), " closed =", 20.0 / 17.0);
  out.writeln("final S2 =", s.state.select(1, 1).items<double>(), " closed =", 16.0 / 17.0);
  out.writeln("converged =", s.converged, " iterations =", s.iterations);
}

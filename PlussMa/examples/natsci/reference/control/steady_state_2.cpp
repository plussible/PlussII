#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto stoich = pluss::make_series({-1.0, 0.0,   1.0, -1.0,   0.0, 1.0}).reshape({3, 2});
  const ctl::RateFn rates = [](const pluss::Series &x) {
    const auto a = x.select(-1, 0), b = x.select(-1, 1), c = x.select(-1, 2);
    return pluss::series::pile({a.mul(2.0).sub(b), b.sub(c.mul(0.5))}, -1);
  };
  const auto gamma = ctl::conservation_laws(stoich);
  const auto total = gamma.matmul(pluss::make_series({1.0, 1.0, 1.0}).unsqueeze(-1)).reshape({1});
  const auto s = ctl::steady_state(rates, stoich, pluss::make_series({1.0, 1.0, 1.0}), gamma, total);
  out.writeln("state =", s.state.items<double>(), " closed =", std::vector<double>{3.0 / 7.0, 6.0 / 7.0, 12.0 / 7.0});
  out.writeln("converged =", s.converged);
}

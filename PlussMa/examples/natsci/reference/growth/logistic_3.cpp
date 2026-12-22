#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const double r = 0.7, k = 10.0, h = 1e-5;
  const auto n0 = pluss::make_series({1.0, 2.0, 4.0});
  const auto t = pluss::make_series({1.5, 1.5, 1.5});
  const auto n = growth::logistic(n0, r, k, t);
  const auto slope = growth::logistic(n0, r, k, t.add(h)).sub(growth::logistic(n0, r, k, t.sub(h))).div(2.0 * h);
  const auto rate = n.mul(r).mul(n.div(k).neg().add(1.0));
  out.writeln("|slope - rate| =", slope.sub(rate).abs().items<double>());
}

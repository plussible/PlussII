#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const ctl::RateFn mm = [](const pluss::Series &x) { return x.mul(10.0).div(x.add(2.0)); };
  const auto x = pluss::make_series({1.0}).unsqueeze(-1);
  for (double rel : {1e-2, 1e-4, 1e-6})
    out.writeln("rel =", rel, " error =", ctl::elasticities(mm, x, rel).sub(20.0 / 9.0).abs().reshape({1}).items<double>()[0]);
}

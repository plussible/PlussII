#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::make_series({0.5, 0.1, 0.3, 0.6}).reshape({2, 2});
  const auto f = demo::fundamental_matrix(t);
  out.writeln("N row 1 =", f.n.select(0, 0).items<double>());
  out.writeln("N row 2 =", f.n.select(0, 1).items<double>());
  out.writeln("expected lifetime =", f.expected_lifetime.items<double>());
  out.writeln("lifetime variance =", f.lifetime_variance.items<double>());
}

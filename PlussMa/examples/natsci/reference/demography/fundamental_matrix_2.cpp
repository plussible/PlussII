#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto s = pluss::make_series({0.5, 0.8, 0.9});
  const auto f = demo::fundamental_matrix(s.reshape({3, 1, 1}));
  out.writeln("s                 =", s.items<double>());
  out.writeln("expected lifetime =", f.expected_lifetime.flatten().items<double>(), " exact", s.neg().add(1.0).reciprocal().items<double>());
  out.writeln("lifetime variance =", f.lifetime_variance.flatten().items<double>(), " exact", s.div(s.neg().add(1.0).square()).items<double>());
}

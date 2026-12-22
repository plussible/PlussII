#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto k2 = pluss::make_series({0.0, 0.1, 0.2, 0.225, 0.25, 0.3, 1.0});
  out.writeln("k^2    =", k2.items<double>());
  out.writeln("growth =", tur::growth_rate(j, pluss::make_series({1.0}), pluss::make_series({20.0}), k2).items<double>());
}

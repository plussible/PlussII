#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto jac = pluss::make_series({0.5, 1.0, 0.0,   -1.5, -1.0, 0.0,   0.0, 0.0, 0.3}).reshape({3, 3});
  const auto k2 = pluss::make_series({0.0, 0.1, 0.225, 0.4, 0.7, 2.0});
  out.writeln("k^2   =", k2.items<double>());
  out.print_defaults(PrintOptions{}.fixed(0));
  out.writeln("modes =", tur::unstable_modes(jac, pluss::make_series({1.0, 20.0, 0.5}), k2).items<double>());
}

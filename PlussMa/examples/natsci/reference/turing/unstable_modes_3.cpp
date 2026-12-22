#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto jac = pluss::make_series({0.5, 1.0,   -1.5, -1.0}).reshape({2, 2}).unsqueeze(0).expand({4, 2, 2}).contiguous();
  const auto diffusion = pluss::make_series({1.0, 1.0,   1.0, 5.0,   1.0, 20.0,   1.0, 40.0}).reshape({4, 2});
  const auto k2 = pluss::make_series({0.225, 0.225, 0.225, 0.225});
  out.writeln("db    =", diffusion.select(1, 1).items<double>());
  out.writeln("modes =", tur::unstable_modes(jac, diffusion, k2).items<double>());
}

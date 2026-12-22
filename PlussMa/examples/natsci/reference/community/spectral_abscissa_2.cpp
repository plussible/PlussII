#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto a = pluss::make_series({-1.0, 2.0, 0.5, -2.0,   -1.0, 0.5, 0.5, -2.0,   -1.0, 3.0, 3.0, -2.0}).reshape({3, 2, 2});
  const auto tr = a.select(1, 0).select(1, 0).add(a.select(1, 1).select(1, 1));
  const auto det = a.select(1, 0).select(1, 0).mul(a.select(1, 1).select(1, 1)).sub(a.select(1, 0).select(1, 1).mul(a.select(1, 1).select(1, 0)));
  out.writeln("abscissa =", com::spectral_abscissa(a).items<double>());
  out.writeln("exact    =", tr.add(tr.square().sub(det.mul(4.0)).sqrt()).mul(0.5).items<double>());
}

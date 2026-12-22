#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto arms = pluss::make_series({0.05, 0.0,   0.0, 0.04,   0.03, 0.025}).reshape({3, 2});
  const auto moments = ms::constant_arms(arms, pluss::make_series({0.35, 0.28, 0.5}), pluss::make_series({0.0, 0.0}));
  out.writeln("muscles =", moments.muscles(), " joints =", moments.joints());
  out.writeln("moment arms at any posture:");
  const auto r = ms::moment_arms(moments, pluss::make_series({0.3, 1.0}));
  for (int i = 0; i < 3; ++i)
    out.writeln(r.select(0, i).items<double>());
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  const auto qd = pluss::make_series({-2.0, -1.0, 0.5, 1.0, 2.0}).unsqueeze(-1);
  const auto v = ms::muscle_tendon_velocity(moments, qd.mul(0.0).add(0.5), qd);
  out.writeln("joint velocity =", qd.reshape({5}).items<double>());
  out.writeln("flexor velocity =", v.select(1, 0).items<double>());
}

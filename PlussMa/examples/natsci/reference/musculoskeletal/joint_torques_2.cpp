#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  const auto force = pluss::make_series({100.0, 200.0, 400.0});
  const auto torque = ms::joint_torques(moments, pluss::make_series({0.5}).expand({3, 1}), pluss::series::pile({force, force}, -1));
  out.writeln("force each =", force.items<double>(), " net torque =", torque.reshape({3}).items<double>());
}

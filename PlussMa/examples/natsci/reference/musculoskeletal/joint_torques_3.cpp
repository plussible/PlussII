#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const ms::Moments moments{.coefficients = pluss::make_series({0.05, 0.0,   0.03, 0.02}).reshape({2, 2, 1}), .reference_length = pluss::make_series({0.3, 0.4}), .reference_angle = pluss::make_series({0.0, 0.0})};
  out.writeln("torques =", ms::joint_torques(moments, pluss::make_series({0.3, 0.9}), pluss::make_series({300.0, 400.0})).items<double>(), " expected", std::vector<double>{0.05 * 300.0 + 0.03 * 400.0, 0.02 * 400.0});
}

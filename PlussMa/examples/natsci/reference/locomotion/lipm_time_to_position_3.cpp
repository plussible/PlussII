#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto v0 = pluss::make_series({0.3, 0.6, 1.2});
  out.writeln("speeds =", v0.items<double>());
  out.writeln("times to x = 0.3 =", loc::lipm_time_to_position(v0.mul(0.0), v0, v0.mul(0.0).add(0.3), tc.expand({3})).items<double>());
}

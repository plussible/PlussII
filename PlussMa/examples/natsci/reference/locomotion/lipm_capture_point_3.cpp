#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto v = pluss::make_series({0.3, 0.8, 1.4});
  out.writeln("speeds         =", v.items<double>());
  out.writeln("capture points =", loc::lipm_capture_point(v.mul(0.0), v, tc.expand({3})).items<double>());
}

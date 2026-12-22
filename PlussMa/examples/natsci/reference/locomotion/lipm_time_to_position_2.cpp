#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({0.1, 0.1, -0.1});
  const auto v0 = pluss::make_series({0.5, 0.5, -0.4});
  const auto x1 = pluss::make_series({0.4, -0.2, 0.2});
  out.writeln("times =", loc::lipm_time_to_position(x0, v0, x1.expand({3}), tc.expand({3})).items<double>());
}

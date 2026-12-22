#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto s = pluss::make_series({0.0, 0.5, 0.8, 0.9, 0.95, 0.99});
  const auto ones = s.mul(0.0).add(1.0);
  const auto u = hemo::womersley_velocity(s, ones.mul(10.0), ones, 1.0, ones);
  out.writeln("s     =", s.items<double>());
  out.writeln("|u|   =", u.abs().items<double>());
  out.writeln("phase =", u.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}

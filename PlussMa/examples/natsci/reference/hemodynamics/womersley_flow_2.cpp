#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto alpha = pluss::make_series({0.5, 1.0, 2.0, 4.0, 8.0, 16.0});
  const auto ones = alpha.mul(0.0).add(1.0);
  const auto q = hemo::womersley_flow(ones, alpha, ones, 1.0, ones);
  out.writeln("alpha =", alpha.items<double>());
  out.writeln("|Q|   =", q.abs().items<double>());
  out.writeln("phase =", q.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}

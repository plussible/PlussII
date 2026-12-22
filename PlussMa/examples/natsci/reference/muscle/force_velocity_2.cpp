#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto v = pluss::series::linspace(-1.0, 1.0, 41, pluss::ScalarType::Float64);
  const auto f = mus::force_velocity(v);
  out.writeln("nondecreasing =", f.diff(1).ge(0.0).all().item<bool>(), " range =", f.amin().item<double>(), "to", f.amax().item<double>());
}

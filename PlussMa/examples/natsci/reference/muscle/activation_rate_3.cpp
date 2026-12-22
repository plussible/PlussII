#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::series::linspace(0.0, 1.0, 5, pluss::ScalarType::Float64);
  out.writeln("activation =", a.items<double>());
  out.writeln("rate       =", mus::activation_rate(a, a.mul(0.0).add(1.0), mus::Params{}).items<double>());
}

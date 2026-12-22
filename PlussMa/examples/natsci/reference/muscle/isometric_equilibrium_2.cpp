#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const mus::Params p;
  const auto length = pluss::series::linspace(0.24, 0.34, 6, pluss::ScalarType::Float64);
  out.writeln("length =", length.items<double>());
  out.writeln("force at a = 1   =", mus::isometric_equilibrium(length.mul(0.0).add(1.0), length, p).force.items<double>());
  out.writeln("force at a = 0.5 =", mus::isometric_equilibrium(length.mul(0.0).add(0.5), length, p).force.items<double>());
}

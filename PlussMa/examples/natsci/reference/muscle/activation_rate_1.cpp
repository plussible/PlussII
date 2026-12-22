#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const double f = std::tanh(0.1) / 2.0, z = 0.5;
  out.writeln("rate at a = 0, e = 1 =", mus::activation_rate(pluss::make_series({0.0}), pluss::make_series({1.0}), p).items<double>(), " closed form", (f + 0.5) / (0.015 * z) + (0.5 - f) * z / 0.060);
  out.writeln("rate at a = e = 0.4  =", mus::activation_rate(pluss::make_series({0.4}), pluss::make_series({0.4}), p).items<double>());
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::series::linspace(2.5, 4.0, 7, pluss::ScalarType::Float64);
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto a = maps::attractor(f, r.mul(0.0).add(0.3), 1000, 200);
  out.writeln("r   =", r.items<double>());
  out.writeln("min =", a.amin(-1, false).items<double>());
  out.writeln("max =", a.amax(-1, false).items<double>());
}

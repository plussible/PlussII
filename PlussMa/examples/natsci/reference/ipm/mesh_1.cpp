#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mesh = ipm::mesh(0.0, 10.0, 5);
  out.writeln("nodes =", mesh.nodes.items<double>());
  out.writeln("h =", mesh.h, " range", mesh.lower, "to", mesh.upper);
}

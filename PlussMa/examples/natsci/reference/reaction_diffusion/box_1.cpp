#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto g = sp::box({50}, {10.0});
  out.writeln("dimensions =", g.dim(), " cells =", g.axes[0].cells, " cell width =", g.axes[0].spacing());
  out.writeln("ends are Neumann:", g.axes[0].lower == sp::Boundary::Neumann, g.axes[0].upper == sp::Boundary::Neumann);
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto g = sp::box({40}, {4.0});
  g.axes[0].lower = sp::Boundary::Dirichlet;
  g.axes[0].lower_value = 0.0;
  g.axes[0].upper = sp::Boundary::Neumann;
  g.axes[0].upper_value = 2.0;
  out.writeln("left is Dirichlet:", g.axes[0].lower == sp::Boundary::Dirichlet, " value =", g.axes[0].lower_value);
  out.writeln("right is Neumann:", g.axes[0].upper == sp::Boundary::Neumann, " outward derivative =", g.axes[0].upper_value);
}

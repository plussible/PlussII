#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  for (std::int64_t n : {4, 8, 16, 32}) {
    const auto mesh = ipm::mesh(-8.0, 8.0, n);
    const double integral = mesh.nodes.square().mul(-0.5).exp().sum().item<double>() * mesh.h;
    out.writeln("n =", n, " error =", std::abs(integral - std::sqrt(2.0 * std::numbers::pi)));
  }
}

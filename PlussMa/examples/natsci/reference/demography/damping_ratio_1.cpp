#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.5, 0.5, 0.3, 0.4}).reshape({2, 2});
  const double tr = 0.9, det = 0.5 * 0.4 - 0.5 * 0.3, root = std::sqrt(tr * tr - 4.0 * det);
  out.writeln("damping ratio =", demo::damping_ratio(a).item<double>());
  out.writeln("exact         =", (tr + root) / (tr - root));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mu_max = pluss::make_series({1.0, 0.8, 1.5});
  const auto half = pluss::make_series({2.0, 1.0, 6.0});
  out.writeln("R* =", com::r_star(mu_max, half, pluss::make_series({0.2, 0.2, 0.2})).items<double>());
}

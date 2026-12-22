#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("R* =", com::r_star(pluss::make_series({0.1}), pluss::make_series({2.0}), pluss::make_series({0.2})).items<double>());
}

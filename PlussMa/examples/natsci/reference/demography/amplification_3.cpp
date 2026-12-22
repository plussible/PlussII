#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.1, 1.0, 0.0, 0.9,  0.1, 3.0, 0.0, 0.9,  0.1, 5.0, 0.0, 0.9}).reshape({3, 2, 2});
  out.writeln("horizon 1 :", demo::amplification(a, 1).maximum.items<double>());
  out.writeln("horizon 60:", demo::amplification(a, 60).maximum.items<double>());
  try {
    demo::amplification(a, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

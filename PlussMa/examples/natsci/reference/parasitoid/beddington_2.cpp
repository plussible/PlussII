#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (double c : {2.0, 5.0}) {
    auto x = pluss::make_series({50.0, 5.0});
    for (int t = 0; t < 2000; ++t)
      x = par::beddington(x, 0.6, 100.0, 0.02, c);
    out.writeln("c =", c, " state at 2000 =", x.items<double>(), " at 2001 =", par::beddington(x, 0.6, 100.0, 0.02, c).items<double>());
  }
}

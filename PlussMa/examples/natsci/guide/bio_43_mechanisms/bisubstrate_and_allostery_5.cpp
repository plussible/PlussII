#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace enzymes = natsci::biology::systems::enzymes;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static enzymes::Step step(int from, int to, double k, int species = -1, double sign = 0.0) { enzymes::Step s; s.from = from; s.to = to; s.k = k; s.species = species; s.product_sign = sign; return s; }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the effective Hill coefficient of an MWC enzyme rises with the number of sites and with the preference of the inactive form
  for (int m : {1, 2, 4, 8}) {
    const auto ch = enzymes::mwc_characteristics(m, vec({0.5}), vec({20.0}), vec({-2.0}));
    out.writeln("m = ", m, ": EC50 ", (ch.ec50).reshape({-1}).select(0, 0).item<double>(), ", Hill coefficient ", (ch.hill).reshape({-1}).select(0, 0).item<double>(), ", dynamic range ", (ch.dynamic_range).reshape({-1}).select(0, 0).item<double>());
  }
  for (double eps : {-1.0, -3.0, -6.0}) {
    const auto ch = enzymes::mwc_characteristics(4, vec({0.5}), vec({20.0}), vec({eps}));
    out.writeln("m = 4, beta eps = ", eps, ": EC50 ", (ch.ec50).reshape({-1}).select(0, 0).item<double>(), ", Hill coefficient ", (ch.hill).reshape({-1}).select(0, 0).item<double>(), ", leakiness ", (ch.leakiness).reshape({-1}).select(0, 0).item<double>());
  }
}

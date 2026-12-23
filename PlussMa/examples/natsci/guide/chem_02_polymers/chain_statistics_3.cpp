#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace polymers = chemistry::polymers;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the most probable (Flory) distribution of chain lengths at conversions 0.5, 0.8 and 0.95: number fraction of x-mers
  const auto x = vec({1.0, 2.0, 5.0, 10.0, 20.0, 50.0});
  out.writeln("chain length x                    ", flat(x));
  for (double p : {0.5, 0.8, 0.95}) {
    out.writeln("number fraction at p = ", p, "     ", flat(polymers::flory_number_fraction(x, p)));
    out.writeln("weight fraction at p = ", p, "     ", flat(polymers::flory_weight_fraction(x, p)));
  }
}

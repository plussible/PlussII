#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace surface = chemistry::surface;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // surface reactions: two gases adsorbed side by side (Langmuir-Hinshelwood), or one adsorbed and one from the gas phase (Eley-Rideal). Rate against the pressure of B
  const auto pb = vec({0.01, 0.1, 1.0, 10.0, 100.0});
  const auto pa = vec({1.0, 1.0, 1.0, 1.0, 1.0});
  out.writeln("pressure of B                         ", flat(pb));
  out.writeln("Langmuir-Hinshelwood rate             ", flat(surface::langmuir_hinshelwood_rate(pa, pb, 1.0, 1.0, 1.0)));
  out.writeln("Eley-Rideal rate                      ", flat(surface::eley_rideal_rate(pa, pb, 1.0, 1.0)));
}

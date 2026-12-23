#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace sp = pluss::ma::natsci::chemistry::spectroscopy;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::vector<double> v, std::int64_t r, std::int64_t c) { return pluss::make_series(v, {r, c}).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // one absorber, molar absorptivity 1.2e4 L/(mol cm), 1 cm cell: five concentrations, one per lane
  const auto conc = mat({2e-6, 5e-6, 1e-5, 2e-5, 5e-5}, 5, 1);
  const auto a = sp::absorbance(vec({1.2e4}), conc, 1.0);
  out.writeln("concentration (mol/L)  ", flat(conc));
  out.writeln("absorbance             ", flat(a));
  out.writeln("transmittance          ", flat(sp::transmittance(a)));
  // doubling the path length doubles the absorbance
  out.writeln("absorbance, 2 cm cell  ", flat(sp::absorbance(vec({1.2e4}), conc, 2.0)));
}

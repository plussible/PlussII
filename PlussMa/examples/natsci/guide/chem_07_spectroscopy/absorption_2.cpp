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
  // two absorbers, X and Y, measured at three wavelengths: rows = wavelengths, absorptivities in L/(mol cm)
  const auto eps = mat({1.0e4, 2.0e3,    // 400 nm
                        4.0e3, 8.0e3,    // 500 nm
                        500.0, 1.5e4},   // 600 nm
                       3, 2);
  // a mixture of 3e-5 mol/L X and 1e-5 mol/L Y in a 1 cm cell: absorbance is additive
  const auto c = vec({3e-5, 1e-5});
  const auto a = sp::absorbance(eps, c, 1.0);
  out.writeln("absorbance at 400, 500, 600 nm  ", flat(a));
  // recover the concentrations from two of the wavelengths by solving the 2x2 linear system
  const auto e2 = mat({1.0e4, 2.0e3, 500.0, 1.5e4}, 2, 2);
  const auto a2 = vec({flat(a)[0], flat(a)[2]});
  const auto back = pluss::ma::natsci::common::dynamics::solve(e2, a2);
  out.writeln("recovered concentrations (mol/L) ", flat(back));
}

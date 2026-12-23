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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // area under each shape on a fine grid (should be 1) and the peak height
  std::vector<double> g;
  for (int i = -4000; i <= 4000; ++i) g.push_back(i * 0.01);
  const auto x = vec(g);
  const auto zero = x.mul(0.0);
  const auto one = zero.add(1.0);
  const double dx = 0.01;
  out.writeln("area: Gaussian, Lorentzian, Voigt  ", std::vector<double>{sp::gaussian(x, zero, one).sum().item<double>() * dx,
      sp::lorentzian(x, zero, one).sum().item<double>() * dx, sp::voigt(x, zero, one, one).sum().item<double>() * dx});
  // the Voigt full width against the common approximation, for several Lorentzian widths with a Gaussian FWHM of 2.355
  const auto lor = vec({0.0, 0.5, 1.0, 2.0, 5.0});
  const auto gau = lor.mul(0.0).add(2.3548);
  out.writeln("Lorentzian FWHM        ", flat(lor));
  out.writeln("approximate Voigt FWHM ", flat(sp::voigt_fwhm_approx(lor, gau)));
  // Doppler broadening of a line at 6000 cm^-1 for a molecule of 28 g/mol at three temperatures
  const auto nu0 = vec({6000.0, 6000.0, 6000.0});
  out.writeln("Doppler sigma (cm^-1)  ", flat(sp::doppler_sigma(nu0, vec({100.0, 300.0, 1000.0}), 0.028)));
}

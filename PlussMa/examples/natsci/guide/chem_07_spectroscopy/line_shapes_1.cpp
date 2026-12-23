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
  // three line shapes with the same centre (0) and comparable widths, sampled from -3 to 3
  const auto x = vec({-3.0, -2.0, -1.0, 0.0, 1.0, 2.0, 3.0});
  const auto zero = vec({0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0});
  const auto one = zero.add(1.0);
  out.writeln("x                       ", flat(x));
  out.writeln("Gaussian  (sigma = 1)   ", flat(sp::gaussian(x, zero, one)));
  out.writeln("Lorentzian (gamma = 1)  ", flat(sp::lorentzian(x, zero, one)));
  out.writeln("Voigt (sigma = gamma = 1)", flat(sp::voigt(x, zero, one, one)));
}

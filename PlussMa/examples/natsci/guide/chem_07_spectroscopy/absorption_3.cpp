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
  // one absorptivity against two concentrations: the species axes disagree
  try {
    sp::absorbance(vec({1.0e4}), vec({3e-5, 1e-5}), 1.0);
  } catch (const pluss::Error &e) {
    out.writeln("mismatched species axes: ", e.message());
  }
  // a single species written with an explicit trailing axis is fine
  out.writeln("one species, one absorptivity: ", flat(sp::absorbance(vec({1.0e4}), mat({3e-5}, 1, 1), 1.0)));
  // a strongly absorbing sample: the law is exact but the transmitted light is below any detector's range
  const auto strong = sp::absorbance(vec({1.2e4}), mat({1e-3}, 1, 1), 1.0);
  out.writeln("absorbance ", flat(strong), " transmittance ", flat(sp::transmittance(strong)));
}

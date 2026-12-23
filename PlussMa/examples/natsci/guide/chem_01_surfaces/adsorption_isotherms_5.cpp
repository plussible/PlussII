#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace surface = chemistry::surface;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the same gas at 1 bar, with K = 2 per bar, once with the pressure in bar and once (wrongly) in pascal
  out.writeln("pressure in bar, K per bar     ", flat(surface::langmuir(vec({1.0}), 2.0)));
  out.writeln("pressure in Pa,  K per bar     ", flat(surface::langmuir(vec({1.0e5}), 2.0)));
  out.writeln("pressure in Pa,  K per pascal  ", flat(surface::langmuir(vec({1.0e5}), 2.0e-5)));
  try {
    out.writeln("negative pressure              ", flat(surface::langmuir(vec({-1.0}), 2.0)));
  } catch (const pluss::Error &e) {
    out.writeln("negative pressure: ", e.message());
  }
}

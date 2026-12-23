#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace muscle = biology::biomechanics::muscle;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a narrower or wider active force-length curve (width_scale), and a stiffer or softer passive curve (strain at unit force)
  const auto length = vec({0.6, 0.8, 1.0, 1.2, 1.4});
  out.writeln("fiber length               ", flat(length));
  for (double w : {0.7, 1.0, 1.4}) out.writeln("active, width scale ", w, "      ", flat(muscle::active_force_length(length, w)));
  for (double e : {0.4, 0.6, 0.9}) out.writeln("passive, strain at unit ", e, "  ", flat(muscle::passive_force_length(length, e)));
}

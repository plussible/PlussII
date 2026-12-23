#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace kinetics = biology::systems::kinetics;
namespace enzymes = biology::systems::enzymes;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto s = vec({0.1, 0.5, 1.0, 5.0, 20.0});
  const double vmax = 10.0, km = 1.0;
  out.writeln("substrate                   ", flat(s));
  out.writeln("Michaelis-Menten            ", flat(kinetics::michaelis_menten(s, vmax, km)));
  const auto inhibitor = s.mul(0.0).add(2.0);
  out.writeln("competitive (I = 2, Ki = 1) ", flat(kinetics::competitive_inhibition(s, inhibitor, vmax, km, 1.0)));
  out.writeln("uncompetitive               ", flat(enzymes::uncompetitive_inhibition(s, inhibitor, vmax, km, 1.0)));
  out.writeln("mixed (Ki = 1, Ki' = 4)     ", flat(enzymes::mixed_inhibition(s, inhibitor, vmax, km, 1.0, 4.0)));
  out.writeln("substrate inhibition        ", flat(enzymes::substrate_inhibition(s, vmax, km, 10.0)));
  out.writeln("Hill activation, n = 3      ", flat(kinetics::hill_activation(s, vmax, 1.0, 3.0)));
}

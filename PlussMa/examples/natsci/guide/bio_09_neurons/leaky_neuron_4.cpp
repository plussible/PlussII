#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace neuro = biology::neuroscience;
int main() {
  OutputEngine out;
  // a simulation needs a positive step and duration
  try {
    neuro::SpikeOptions options; options.dt = 0.0;
    (void)neuro::simulate_lif(vec({-65.0}), 10.0, -65.0, 10.0, 2.0, -50.0, -65.0, options);
  } catch (const pluss::Error &e) {
    out.writeln("zero time step: ", e.message());
  }
  // a subthreshold drive never fires, and the interval is reported as infinity rather than as an error
  const auto isi = neuro::lif_interspike_interval(10.0, -65.0, 10.0, vec({1.0, 1.5, 1.51}), -50.0, -65.0, vec({1.0, 1.5, 1.51}));
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  out.writeln("interval at 1.0, 1.5, 1.51 nA = ", flat(isi));
}

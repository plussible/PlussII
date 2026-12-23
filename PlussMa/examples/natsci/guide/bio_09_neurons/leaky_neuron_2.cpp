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
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the current-frequency curve of a leaky neuron: the firing rate is 1000 / (interspike interval in ms) spikes per second
  const auto current = vec({1.4, 1.5, 1.6, 2.0, 3.0, 5.0, 10.0});
  const auto isi = neuro::lif_interspike_interval(10.0, -65.0, 10.0, current, -50.0, -65.0, current);
  out.writeln("current (nA)       ", flat(current));
  out.writeln("interval (ms)      ", flat(isi));
  out.writeln("rate (spikes/s)    ", flat(isi.reciprocal().mul(1000.0)));
  // the voltage the neuron relaxes to for each current, drive = rest + R I, against the threshold of -50 mV
  out.writeln("drive voltage (mV) ", flat(current.mul(10.0).add(-65.0)));
}

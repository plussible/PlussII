#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace neuro = biology::neuroscience;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a leaky neuron: membrane time constant 10 ms, rest -65 mV, resistance 10 Mohm, threshold -50 mV, reset -65 mV
  const double tau = 10.0, rest = -65.0, resistance = 10.0, threshold = -50.0, reset = -65.0;
  // injected currents in nA: below, near and above the threshold current of 1.5 nA
  const auto current = vec({1.0, 1.6, 2.0, 3.0});
  const auto like = current;
  const auto isi = neuro::lif_interspike_interval(tau, rest, resistance, current, threshold, reset, like);
  out.writeln("current (nA)                  ", flat(current));
  out.writeln("exact interspike interval (ms) ", flat(isi));

  // the same neurons simulated for 200 ms, all four at once
  neuro::SpikeOptions options;
  options.dt = 0.05;
  options.t_end = 200.0;
  const auto run = neuro::simulate_lif(vec({rest, rest, rest, rest}), tau, rest, resistance, current, threshold, reset, options);
  out.writeln("spikes in 200 ms               ", flat(run.count));
  out.writeln("first three spike times (ms), 2.0 nA neuron: ", std::vector<double>{flat(run.times.select(0, 2))[0], flat(run.times.select(0, 2))[1], flat(run.times.select(0, 2))[2]});
}

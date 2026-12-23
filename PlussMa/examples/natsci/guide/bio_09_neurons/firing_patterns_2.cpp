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
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a regular-spiking Izhikevich neuron under five different input currents in one call
  const auto current = vec({2.0, 4.0, 6.0, 10.0, 20.0});
  const auto v0 = vec({-65.0, -65.0, -65.0, -65.0, -65.0});
  const auto state0 = v0.unsqueeze(-1).unite(std::vector<pluss::Series>{v0.mul(0.2).unsqueeze(-1)}, -1);
  neuro::SpikeOptions options; options.dt = 0.1; options.t_end = 500.0; options.max_spikes = 200;
  const auto run = neuro::simulate_izhikevich(state0, current, {}, options);
  out.writeln("input current      ", flat(current));
  out.writeln("spikes in 500 ms   ", flat(run.count));
  out.writeln("first spike (ms)   ", std::vector<double>{flat(run.times)[0], flat(run.times)[200], flat(run.times)[400], flat(run.times)[600], flat(run.times)[800]});
}

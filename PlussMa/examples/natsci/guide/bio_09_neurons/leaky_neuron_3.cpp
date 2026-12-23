#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace neuro = biology::neuroscience;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // three membrane time constants in one batch, all driven with 2 nA: the exact interval and the simulated spike count in 100 ms
  const auto tau = vec({5.0, 10.0, 20.0});
  const auto isi = neuro::lif_interspike_interval(tau, -65.0, 10.0, 2.0, -50.0, -65.0, tau);
  out.writeln("time constant (ms)       ", tau);
  out.writeln("exact interval (ms)      ", isi);
  neuro::SpikeOptions options; options.dt = 0.05; options.t_end = 100.0;
  const auto run = neuro::simulate_lif(vec({-65.0, -65.0, -65.0}), tau, -65.0, 10.0, 2.0, -50.0, -65.0, options);
  out.writeln("spikes in 100 ms         ", run.count);
  out.writeln("exact count (100 / interval) ", isi.reciprocal().mul(100.0));
}

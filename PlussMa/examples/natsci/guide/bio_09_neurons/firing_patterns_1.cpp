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
  // Izhikevich neurons: v starts at -65 mV, u at b v. Four classic parameter sets, one lane each.
  neuro::IzhikevichParams p;
  p.a = vec({0.02, 0.02, 0.02, 0.1});
  p.b = vec({0.2, 0.2, 0.25, 0.2});
  p.c = vec({-65.0, -50.0, -65.0, -65.0});
  p.d = vec({8.0, 2.0, 2.0, 2.0});
  const auto v0 = vec({-65.0, -65.0, -65.0, -65.0});
  const auto u0 = v0.mul(vec({0.2, 0.2, 0.25, 0.2}));
  const auto state0 = v0.unsqueeze(-1).unite(std::vector<pluss::Series>{u0.unsqueeze(-1)}, -1);
  neuro::SpikeOptions options;
  options.dt = 0.1;
  options.t_end = 500.0;
  options.max_spikes = 200;
  const auto run = neuro::simulate_izhikevich(state0, 10.0, p, options);
  out.writeln("regular spiking, chattering, low-threshold spiking, fast spiking: spikes in 500 ms = ", flat(run.count));
  const auto t = flat(run.times);
  const std::vector<std::string> names = {"regular spiking", "chattering", "low-threshold spiking", "fast spiking"};
  for (int lane = 0; lane < 4; ++lane) {
    std::vector<double> first;
    for (int k = 0; k < 6; ++k) first.push_back(t[lane * 200 + k]);
    out.writeln(names[lane], ": first spike times (ms) ", first);
  }
}

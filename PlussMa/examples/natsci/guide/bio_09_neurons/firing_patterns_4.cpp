#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace neuro = biology::neuroscience;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // unused spike slots hold -1: averaging the whole row mixes real spike times with the filler
  neuro::IzhikevichParams p;
  p.a = vec({0.02});
  p.b = vec({0.2});
  p.c = vec({-65.0});
  p.d = vec({8.0});
  const auto v0 = vec({-65.0});
  const auto state0 = v0.unsqueeze(-1).unite(std::vector<pluss::Series>{v0.mul(0.2).unsqueeze(-1)}, -1);
  neuro::SpikeOptions options;
  options.dt = 0.1;
  options.t_end = 100.0;
  options.max_spikes = 20;
  const auto run = neuro::simulate_izhikevich(state0, 10.0, p, options);
  const auto t = flat(run.times);
  const int count = static_cast<int>(flat(run.count)[0]);
  const auto slots = run.times.reshape({run.times.numel()});
  const double all = slots.slice(0, 0, 20, 1).sum().item<double>(), real = slots.slice(0, 0, count, 1).sum().item<double>();
  out.writeln("spikes ", count, ", slots ", 20, ", mean of all slots ", all / 20, ", mean of the real spikes ", real / count);
}

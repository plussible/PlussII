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
  // the step must be small against the membrane time constant: a coarse step misses spikes
  const auto current = vec({2.0});
  for (double dt : {0.05, 2.0, 10.0, 20.0}) {
    neuro::SpikeOptions options;
    options.dt = dt;
    options.t_end = 200.0;
    const auto run = neuro::simulate_lif(vec({-65.0}), 10.0, -65.0, 10.0, current, -50.0, -65.0, options);
    out.writeln("dt = ", dt, ": spikes in 200 ms = ", flat(run.count));
  }
  out.writeln("exact count = 200 / 13.8629 = ", 200.0 / 13.8629);
}

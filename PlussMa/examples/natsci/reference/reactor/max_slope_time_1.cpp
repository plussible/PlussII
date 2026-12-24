#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a temperature that jumps from 1000 K to 2500 K around t = 0.48 ms, sampled every 0.1 ms; times as a std::vector<double>
  const std::vector<double> times{0.0, 1e-4, 2e-4, 3e-4, 4e-4, 5e-4, 6e-4, 7e-4, 8e-4, 9e-4, 1e-3};
  const auto temperature = vec(times).sub(4.8e-4).div(1e-4).neg().exp().add(1.0).reciprocal().mul(1500.0).add(1000.0);
  out.writeln("temperature (K)           ", temperature);
  out.writeln("steepest rise at (ms)     ", rx::max_slope_time(times, temperature).mul(1e3));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three vessels as lanes: the jump comes at 0.28, 0.48 and 0.68 ms; the answer is the middle of the sampled interval where the rise is steepest, and each lane gets its own time
  const auto times = vec({0.0, 1e-4, 2e-4, 3e-4, 4e-4, 5e-4, 6e-4, 7e-4, 8e-4, 9e-4, 1e-3});
  const auto centre = vec({2.8e-4, 4.8e-4, 6.8e-4});
  const auto temperature = times.unsqueeze(-1).sub(centre).div(1e-4).neg().exp().add(1.0).reciprocal().mul(1500.0).add(1000.0);   // [11, 3]
  out.writeln("jump centred at (ms)      ", centre.mul(1e3));
  out.writeln("steepest rise at (ms)     ", rx::max_slope_time(times, temperature).mul(1e3));
}

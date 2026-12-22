#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  out.writeln("same seed, largest difference =", vr::resample(20, 100, 9).sub(vr::resample(20, 100, 9)).abs().amax().item<double>());
  out.writeln("other seed, largest difference =", vr::resample(20, 100, 9).sub(vr::resample(20, 100, 10)).abs().amax().item<double>());
}

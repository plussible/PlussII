#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const std::int64_t s = 100;
  const double sigma = 0.15, connectance = 0.5, d = 1.0;
  for (double tau : {-0.64, 0.0, 0.64}) {
    const auto m = com::random_community(s, 20, sigma, connectance, tau, d, 5);
    out.writeln("tau =", tau, " mean abscissa =", com::spectral_abscissa(m).mean().item<double>(), " prediction", sigma * std::sqrt(s * connectance) * (1.0 + tau) - d);
  }
}

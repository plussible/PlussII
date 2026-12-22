#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto counts = pluss::make_series({100.0, 104.0, 99.0, 108.0, 115.0, 111.0, 120.0, 128.0});
  const auto drifts = pluss::series::linspace(-0.02, 0.12, 8, pluss::ScalarType::Float64).items<double>();
  for (double mu : drifts)
    out.writeln("mu =", mu, " loglik =", pva::loglik(counts, {.mu = mu, .sigma2 = 0.01, .eta2 = 0.0}));
  out.writeln("mean log change =", counts.log().diff(1).mean().item<double>());
}

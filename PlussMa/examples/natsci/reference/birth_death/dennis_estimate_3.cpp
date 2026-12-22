#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto times = pluss::make_series({0.0, 1.0, 3.0, 4.0, 7.0, 8.0});
  const auto counts = pluss::make_series({100.0, 108.0, 123.0, 131.0, 160.0, 171.0});
  const auto e = bd::dennis_estimate(counts, times);
  out.writeln("mu =", e.mu.item<double>(), " sigma2 =", e.sigma2.item<double>(), " se(mu) =", e.mu_standard_error.item<double>());
  try {
    bd::dennis_estimate(counts.slice(0, 0, 2, 1), times.slice(0, 0, 2, 1));
  } catch (const pluss::Error &err) {
    out.writeln(err.message());
  }
}

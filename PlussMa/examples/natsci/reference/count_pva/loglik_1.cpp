#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto counts = pluss::make_series({100.0, 104.0, 99.0, 108.0, 115.0, 111.0, 120.0, 128.0});
  const double mu = 0.04, sigma2 = 0.01;
  const auto change = counts.log().diff(1);
  const auto direct = change.sub(mu).square().div(2.0 * sigma2).add(0.5 * std::log(2.0 * std::numbers::pi * sigma2)).sum().neg();
  out.writeln("filter =", pva::loglik(counts, {.mu = mu, .sigma2 = sigma2, .eta2 = 0.0}));
  out.writeln("direct =", direct.item<double>());
}

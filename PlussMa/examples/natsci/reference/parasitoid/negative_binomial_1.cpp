#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double lambda = 2.0, a = 0.05, c = 1.0, k = 0.8;
  const auto next = par::negative_binomial(pluss::make_series({100.0, 10.0}), lambda, a, c, k);
  const double escape = std::pow(1.0 + a * 10.0 / k, -k);
  out.writeln("next =", next.items<double>());
  out.writeln("exact =", std::vector<double>{lambda * 100.0 * escape, c * 100.0 * (1.0 - escape)});
}

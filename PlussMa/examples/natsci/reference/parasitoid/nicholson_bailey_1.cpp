#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto next = par::nicholson_bailey(pluss::make_series({100.0, 10.0}), 2.0, 0.05, 1.0);
  out.writeln("next =", next.items<double>());
  out.writeln("exact =", std::vector<double>{200.0 * std::exp(-0.5), 100.0 * (1.0 - std::exp(-0.5))});
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto next = par::beddington(pluss::make_series({50.0, 0.0}), 1.0, 100.0, 0.05, 1.0);
  out.writeln("next =", next.items<double>());
  out.writeln("exact hosts =", 50.0 * std::exp(1.0 * (1.0 - 0.5)));
}

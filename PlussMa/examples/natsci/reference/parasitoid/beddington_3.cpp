#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto state = pluss::make_series({50.0, 5.0}).unsqueeze(0).expand({3, 2});
  const auto next = par::beddington(state, pluss::make_series({0.5, 1.0, 2.0}), 100.0, 0.05, 1.0);
  for (int i = 0; i < 3; ++i)
    out.writeln(next.select(0, i).items<double>());
}

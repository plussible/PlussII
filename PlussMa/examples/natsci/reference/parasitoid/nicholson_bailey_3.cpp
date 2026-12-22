#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto state = pluss::make_series({100.0, 10.0}).unsqueeze(0).expand({3, 2});
  const auto a = pluss::make_series({0.01, 0.05, 0.1});
  out.writeln("hosts and parasitoids per lane:");
  const auto next = par::nicholson_bailey(state, 2.0, a, 1.0);
  for (int i = 0; i < 3; ++i)
    out.writeln(next.select(0, i).items<double>());
}

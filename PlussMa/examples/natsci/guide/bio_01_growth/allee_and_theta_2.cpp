#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace growth = biology::population::growth;
namespace dynamics = biology::dynamics;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a strong Allee effect with threshold 2 and capacity 10: a population on either side of 2, in one batch
  const auto start = vec({1.0, 1.9, 2.1, 4.0, 12.0});
  const auto rate = [](const pluss::Series &n) { return growth::strong_allee_rate(n, 1.0, 2.0, 10.0); };
  out.writeln("start      ", start);
  for (double t : {2.0, 5.0, 10.0}) out.writeln("time ", t, "  ", dynamics::simulate(rate, start, 0.0, t, 800));
}

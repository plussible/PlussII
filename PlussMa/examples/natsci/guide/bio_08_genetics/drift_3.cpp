#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace genetics = biology::genetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // selection against drift: a population of 100 where A starts at 10% with a 5% advantage per copy, 500 replicates, against the neutral case
  for (double s : {0.0, 0.05, 0.2}) {
    const auto p0 = vec(std::vector<double>(500, 0.1));
    const auto run = genetics::simulate(p0, 100, genetics::additive(s), 4000, 5);
    const int fixed = static_cast<int>(run.frequency.ge(1.0).to(pluss::ScalarType::Float64).sum().item<double>());
    out.writeln("s = ", s, ": A fixed in ", fixed, " of 500 populations (", fixed / 500.0, ")");
  }
}

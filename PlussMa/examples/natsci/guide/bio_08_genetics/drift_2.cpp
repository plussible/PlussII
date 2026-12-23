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
  // drift is stronger in a small population: 300 neutral replicate populations of 10, 50 and 250 individuals, all starting at 50%
  for (std::int64_t n : {10, 50, 250}) {
    const auto p0 = vec(std::vector<double>(300, 0.5));
    const auto run = genetics::simulate(p0, n, genetics::additive(0.0), 6000, 11);
    const int fixed = static_cast<int>(run.frequency.ge(1.0).to(pluss::ScalarType::Float64).sum().item<double>());
    out.writeln("population ", n, ": all 300 populations had lost an allele after ", run.generations, " generations (", run.absorbed ? "yes" : "no", "); A won in ", fixed);
  }
}

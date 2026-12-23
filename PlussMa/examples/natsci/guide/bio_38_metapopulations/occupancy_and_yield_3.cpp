#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace dynamics = natsci::common::dynamics;
namespace ecology = biology::population::ecology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a logistic stock (r = 0.5, K = 100) fished with effort E at catchability q = 0.01: dN/dt = r N (1 - N/K) - q E N
  const double r = 0.5, K = 100.0, q = 0.01;
  out.writeln("maximum sustainable yield r K / 4 = ", flat(ecology::maximum_sustainable_yield(r, K, vec({0.0})))[0]);
  for (double effort : {5.0, 12.5, 25.0, 40.0, 60.0}) {
    const auto n = ecology::effort_equilibrium(r, K, q, effort, vec({0.0}));
    const auto y = ecology::effort_yield(r, K, q, effort, vec({0.0}));
    out.writeln("effort ", effort, ": stock ", flat(n)[0], ", yield ", flat(y)[0]);
  }
}

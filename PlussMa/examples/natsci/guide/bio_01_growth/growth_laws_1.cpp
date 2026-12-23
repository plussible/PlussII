#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace growth = biology::population::growth;
namespace dynamics = biology::dynamics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto n0 = vec({1.5});
  const auto exact = growth::logistic(n0, 0.7, 10.0, 2.0);
  const auto rate = [](const pluss::Series &n) { return growth::logistic_rate(n, 0.7, 10.0); };
  const auto numeric = dynamics::simulate(rate, n0, 0.0, 2.0, 200);
  out.writeln("closed form n(2) = ", flat(exact));
  out.writeln("RK4 n(2)         = ", flat(numeric));
  out.writeln("Gompertz n(2)    = ", flat(growth::gompertz(n0, 0.7, 10.0, 2.0)));
  const auto lanes = vec({1.5, 1.5, 1.5});
  out.writeln("three growth rates, one call: ", flat(growth::logistic(lanes, vec({0.1, 0.7, 1.0}), 10.0, 2.0)));
}

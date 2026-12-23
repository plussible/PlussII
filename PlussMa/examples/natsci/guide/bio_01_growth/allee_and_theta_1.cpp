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
  // strong Allee effect: r = 1, threshold A = 2, capacity K = 10
  const auto sizes = vec({1.0, 2.0, 5.0, 10.0});
  out.writeln("size          ", flat(sizes));
  out.writeln("Allee rate    ", flat(growth::strong_allee_rate(sizes, 1.0, 2.0, 10.0)));
  // start just below and just above the threshold, integrate to t = 10
  const auto start = vec({1.9, 2.1});
  const auto rate = [](const pluss::Series &n) { return growth::strong_allee_rate(n, 1.0, 2.0, 10.0); };
  out.writeln("start         ", flat(start));
  out.writeln("size at t=10  ", flat(dynamics::simulate(rate, start, 0.0, 10.0, 400)));
  // theta-logistic: theta below 1 slows growth near zero, above 1 delays the slowdown
  const auto n = vec({5.0, 5.0, 5.0});
  const auto theta = vec({0.5, 1.0, 2.0});
  out.writeln("theta         ", flat(theta));
  out.writeln("rate at n=5   ", flat(growth::theta_logistic_rate(n, 0.7, 10.0, theta)));
}

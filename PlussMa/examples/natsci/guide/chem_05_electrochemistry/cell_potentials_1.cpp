#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a one-electron couple with standard potential 0.77 V, at 298.15 K, for a ten-fold range of Q
  const auto temperature = vec({298.15, 298.15, 298.15, 298.15});
  const auto q = vec({0.01, 0.1, 1.0, 10.0});
  const auto e = ec::nernst(vec({0.77, 0.77, 0.77, 0.77}), temperature, 1.0, q);
  out.writeln("reaction quotient  ", flat(q));
  out.writeln("potential (V)      ", flat(e));
  // the same quotients for a two-electron couple: the slope halves
  const auto e2 = ec::nernst(vec({0.34, 0.34, 0.34, 0.34}), temperature, 2.0, q);
  out.writeln("two-electron (V)   ", flat(e2));
  // temperature changes the slope: Q = 10 at three temperatures
  const auto t3 = vec({278.15, 298.15, 318.15});
  const auto e3 = ec::nernst(vec({0.0, 0.0, 0.0}), t3, 1.0, vec({10.0, 10.0, 10.0}));
  out.writeln("potential at Q = 10 (mV), 5/25/45 C  ", flat(e3.mul(1000.0)));
}

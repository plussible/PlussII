#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace polymers = pluss::subsp::natsci::chemistry::polymers;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace polymers = chemistry::polymers;
  namespace sg = chemistry::step_growth;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  out.print_defaults(PrintOptions{}.sci(6));
  const auto chi = pluss::series::full({3}, 1.0, f64);
  const auto n1 = pluss::series::ones({3}, f64);
  const auto n2 = pluss::series::make({10.0, 100.0, 1000.0});
  const auto b = polymers::fh_binodal(chi, n1, n2);
  out.writeln("low =", flat(b.low), " high =", flat(b.high));
}

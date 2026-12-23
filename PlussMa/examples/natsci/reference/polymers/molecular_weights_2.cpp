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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n = pluss::series::arange(1, 101, 1, f64).eq(50.0).to(f64);
  const auto m = polymers::molecular_weights(pluss::series::arange(1, 101, 1, f64), n, 104.15);
  out.writeln("Mn =", m.mn.item<double>(), " Mw =", m.mw.item<double>(), " Mz =", m.mz.item<double>(), " dispersity =", m.dispersity.item<double>());
}

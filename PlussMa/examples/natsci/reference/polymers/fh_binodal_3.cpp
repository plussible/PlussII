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
  const auto chi = pluss::series::make({0.65, 0.8, 1.0});
  const auto n1 = pluss::series::ones({3}, f64), n2 = pluss::series::full({3}, 100.0, f64);
  const auto b = polymers::fh_binodal(chi, n1, n2);
  const auto spinodal = [&](const pluss::Series &p) { return p.neg().add(1.0).reciprocal().add(p.mul(100.0).reciprocal()).mul(0.5); };
  out.writeln("chi =", flat(chi));
  out.writeln("chi_s at the low phase =", flat(spinodal(b.low)), " at the high phase =", flat(spinodal(b.high)));
}

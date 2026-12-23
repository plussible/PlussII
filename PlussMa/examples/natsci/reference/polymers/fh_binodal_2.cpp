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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto chi = pluss::series::make({0.65, 0.8, 1.0});
  const auto n1 = pluss::series::ones({3}, f64), n2 = pluss::series::full({3}, 100.0, f64);
  const auto b = polymers::fh_binodal(chi, n1, n2);
  const auto mu1 = [&](const pluss::Series &p) { return p.neg().add(1.0).log().add(p.mul(1.0 - 0.01)).add(chi.mul(p.square())); };
  const auto mu2 = [&](const pluss::Series &p) { return p.log().mul(0.01).add(p.neg().add(1.0).mul(0.01 - 1.0)).add(chi.mul(p.neg().add(1.0).square())); };
  out.writeln("low =", flat(b.low), " high =", flat(b.high));
  out.writeln("mu1 difference =", flat(mu1(b.high).sub(mu1(b.low))), " mu2 difference =", flat(mu2(b.high).sub(mu2(b.low))));
}

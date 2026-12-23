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
  const auto chi = pluss::series::make({2.5, 3.0});
  const auto one = pluss::series::ones({2}, f64);
  const auto b = polymers::fh_binodal(chi, one, one);
  out.writeln("low =", flat(b.low), " high =", flat(b.high), " sum =", flat(b.low.add(b.high)));
  const auto residual = b.high.div(b.high.neg().add(1.0)).log().sub(chi.mul(b.high.mul(2.0).sub(1.0)));
  out.writeln("residual of the exact relation =", flat(residual));
}

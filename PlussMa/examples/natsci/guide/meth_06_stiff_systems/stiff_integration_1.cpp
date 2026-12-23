#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace stiff = pluss::ma::natsci::common::stiff;

// Robertson's chemical kinetics problem: A -> B (slow, 0.04), 2 B -> B + C (very fast, 3e7), B + C -> A + C (fast, 1e4)
static pluss::Series robertson(const pluss::Series &y) {
  const pluss::Series a = y.select(-1, 0), b = y.select(-1, 1), c = y.select(-1, 2);
  const pluss::Series bc = b.mul(c).mul(1.0e4);
  const pluss::Series bb = b.square().mul(3.0e7);
  const pluss::Series da = a.mul(-0.04).add(bc);
  const pluss::Series db = a.mul(0.04).sub(bc).sub(bb);
  return da.unsqueeze(-1).unite(std::vector<pluss::Series>{db.unsqueeze(-1), bb.unsqueeze(-1)}, -1);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(5).with_sep(""));
  const pluss::Series y0 = pluss::make_series(std::vector<double>{1.0, 0.0, 0.0}, {3}).to(pluss::ScalarType::Float64);
  const auto r = stiff::integrate(robertson, y0, 0.0, 40.0);
  const auto y = r.y.host<double>();
  out.writeln("y(40) = [", y[0], ", ", y[1], ", ", y[2], "]   (reference 7.158e-01, 9.185e-06, 2.842e-01)");
  out.print_defaults(PrintOptions{}.fixed(10).with_sep(""));
  out.writeln("mass balance y1 + y2 + y3 - 1 = ", y[0] + y[1] + y[2] - 1.0);
  out.writeln("converged: ", r.converged ? "yes" : "no", ", accepted steps ", r.steps, ", rejected steps ", r.rejected);
  out.writeln("rate evaluations ", r.rhs_evaluations, ", Jacobian evaluations ", r.jacobian_evaluations);
}

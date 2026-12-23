#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace stiff = pluss::ma::natsci::common::stiff;

static const double mu = 100.0;

// van der Pol oscillator y1' = y2, y2' = mu (1 - y1^2) y2 - y1; the damping is large, so the system is stiff
static pluss::Series vdp(const pluss::Series &y) {
  const pluss::Series y1 = y.select(-1, 0), y2 = y.select(-1, 1);
  const pluss::Series d2 = y1.square().neg().add(1.0).mul(y2).mul(mu).sub(y1);
  return y2.unsqueeze(-1).unite(std::vector<pluss::Series>{d2.unsqueeze(-1)}, -1);
}
// its Jacobian [[0, 1], [-2 mu y1 y2 - 1, mu (1 - y1^2)]]
static pluss::Series vdp_jacobian(const pluss::Series &y) {
  const pluss::Series y1 = y.select(-1, 0), y2 = y.select(-1, 1);
  const pluss::Series zero = y1.mul(0.0), one = zero.add(1.0);
  const pluss::Series row0 = zero.unsqueeze(-1).unite(std::vector<pluss::Series>{one.unsqueeze(-1)}, -1);
  const pluss::Series row1 = y1.mul(y2).mul(-2.0 * mu).sub(1.0).unsqueeze(-1).unite(std::vector<pluss::Series>{y1.square().neg().add(1.0).mul(mu).unsqueeze(-1)}, -1);
  return row0.unsqueeze(-2).unite(std::vector<pluss::Series>{row1.unsqueeze(-2)}, -2);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const pluss::Series y0 = pluss::make_series(std::vector<double>{2.0, 0.0}, {2}).to(pluss::ScalarType::Float64);
  const auto numeric = stiff::integrate(vdp, y0, 0.0, 200.0);
  const auto analytic = stiff::integrate(vdp, y0, 0.0, 200.0, stiff::Options{}, vdp_jacobian);
  const auto a = numeric.y.host<double>(), b = analytic.y.host<double>();
  out.writeln("finite-difference Jacobian: y(200) = [", a[0], ", ", a[1], "], ", numeric.steps, " steps, ", numeric.rhs_evaluations, " rate evaluations, ", numeric.jacobian_evaluations, " Jacobians");
  out.writeln("analytic Jacobian:         y(200) = [", b[0], ", ", b[1], "], ", analytic.steps, " steps, ", analytic.rhs_evaluations, " rate evaluations, ", analytic.jacobian_evaluations, " Jacobians");
  out.writeln("largest difference between the two answers: ", numeric.y.sub(analytic.y).abs().max().item<double>());
}

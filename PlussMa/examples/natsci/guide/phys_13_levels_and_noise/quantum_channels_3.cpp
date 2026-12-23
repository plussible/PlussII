#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace quantum = pluss::ma::natsci::physics::quantum;
static pluss::Series cx(const std::vector<double> &re, const std::vector<double> &im, const std::vector<std::int64_t> &shape) {
  const auto f64 = pluss::ScalarType::Float64;
  return pluss::series::complex(pluss::make_series(re, shape).to(f64), pluss::make_series(im, shape).to(f64));
}
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
static quantum::Op pauli_x() { return quantum::op(cx({0, 1, 1, 0}, {0, 0, 0, 0}, {2, 2})); }
static quantum::Op pauli_y() { return quantum::op(cx({0, 0, 0, 0}, {0, -1, 1, 0}, {2, 2})); }
static quantum::Op pauli_z() { return quantum::op(cx({1, 0, 0, -1}, {0, 0, 0, 0}, {2, 2})); }
static quantum::Op identity2() { return quantum::op(cx({1, 0, 0, 1}, {0, 0, 0, 0}, {2, 2})); }
static quantum::Op plus(const quantum::Op &a, const quantum::Op &b) { return quantum::op(a.value().add(b.value()), a.spaces()); }
static quantum::Op times(double c, const quantum::Op &a) { return quantum::op(a.value().mul(c), a.spaces()); }
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // amplitude damping with strength g: an excited spin drops to the lower level with probability g; K0 keeps the state, K1 is the jump
  const double g = 0.2;
  const auto damping = quantum::channel({quantum::op(cx({1, 0, 0, std::sqrt(1.0 - g)}, {0, 0, 0, 0}, {2, 2})), quantum::op(cx({0, std::sqrt(g), 0, 0}, {0, 0, 0, 0}, {2, 2}))});
  const auto upper = quantum::density(quantum::ket(cx({0, 1}, {0, 0}, {2})));
  const auto p1 = quantum::op(cx({0, 0, 0, 1}, {0, 0, 0, 0}, {2, 2}));
  // applying the same channel again and again: the excited population falls as (1 - g)^n
  auto state = upper;
  for (int n = 0; n <= 6; ++n) {
    out.writeln("after ", n, " applications: population ", flat(quantum::expect(p1, state)), " (formula ", std::pow(1.0 - g, n), "), purity ", flat(quantum::purity(state)), ", entropy ", flat(quantum::entropy(state)), " bit");
    state = quantum::apply(damping, state);
  }
  // a superposition loses its coherence at the slower rate sqrt(1 - g) per step
  const auto plus_state = quantum::density(quantum::normalize(quantum::ket(cx({1, 1}, {0, 0}, {2}))));
  const auto after = quantum::apply(damping, plus_state);
  out.writeln("off-diagonal element of |+><+| before and after one application: ", flat(plus_state.value().real())[1], " and ", flat(after.value().real())[1], " (sqrt(1 - g) / 2 = ", std::sqrt(1.0 - g) / 2.0, ")");
}

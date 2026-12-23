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
  const auto zero = quantum::ket(cx({1, 0}, {0, 0}, {2}));
  const auto one = quantum::ket(cx({0, 1}, {0, 0}, {2}));
  const auto plus_state = quantum::normalize(quantum::ket(cx({1, 1}, {0, 0}, {2})));
  // fidelity measures how alike two states are: 1 for equal states, 0 for orthogonal ones
  out.writeln("fidelity(|0>, |0>) = ", flat(quantum::fidelity(zero, zero)), ", (|0>, |1>) = ", flat(quantum::fidelity(zero, one)), ", (|0>, |+>) = ", flat(quantum::fidelity(zero, plus_state)));
  out.writeln("root fidelity (|0>, |+>) = ", flat(quantum::root_fidelity(zero, plus_state)), " = |<0|+>|");
  // for a mixed state, compare a pure state and a density matrix; a completely mixed spin is 1/2 alike to any pure state
  const auto mixed = quantum::op(cx({0.5, 0, 0, 0.5}, {0, 0, 0, 0}, {2, 2}));
  out.writeln("fidelity(|0>, maximally mixed) = ", flat(quantum::fidelity(zero, mixed)), ", purity = ", flat(quantum::purity(mixed)), ", entropy = ", flat(quantum::entropy(mixed)), " bit");
  // U = exp(-i H t) for H = X / 2 and t = pi is -i X: it takes |0> to |1> up to a phase
  const auto u = quantum::unitary(times(0.5, pauli_x()), std::numbers::pi);
  out.writeln("real part of U      = ", flat(u.value().real()));
  out.writeln("imaginary part of U = ", flat(u.value().imag()));
  // as a channel with this one Kraus operator, the unitary acts on any state and gives a density matrix
  const auto p1 = quantum::op(cx({0, 0, 0, 1}, {0, 0, 0, 0}, {2, 2}));
  const auto turned = quantum::apply(quantum::channel({u}), zero);
  out.writeln("population of |1> after the pulse = ", flat(quantum::expect(p1, turned)), ", purity = ", flat(quantum::purity(turned)));
}

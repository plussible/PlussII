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
static quantum::Op chain(double field) {
  const auto I = identity2(), X = pauli_x(), Z = pauli_z();
  const auto zz01 = quantum::tensor(quantum::tensor(Z, Z), I), zz12 = quantum::tensor(quantum::tensor(I, Z), Z);
  const auto x0 = quantum::tensor(quantum::tensor(X, I), I), x1 = quantum::tensor(quantum::tensor(I, X), I), x2 = quantum::tensor(quantum::tensor(I, I), X);
  return plus(times(-1.0, plus(zz01, zz12)), times(-field, plus(plus(x0, x1), x2)));
}
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto h = chain(1.0);
  const auto levels = quantum::spectrum(h);
  const auto e = flat(levels.values);
  // the columns of the eigenvector matrix are the energy eigenstates; a state in one level only is stationary
  const auto first = quantum::ket(levels.vectors.value().select(-1, 0), h.spaces());
  const auto second = quantum::ket(levels.vectors.value().select(-1, 1), h.spaces());
  const auto times_ = vec({0.0, 1.0, 2.0, 5.0});
  out.writeln("overlap with the ground state at t = 0, 1, 2, 5, starting in it: ", flat(quantum::fidelity(first, quantum::schrod(h, first, times_))));
  // a superposition of the two lowest levels beats at their gap: it returns to itself after 2 pi / gap
  const double gap = e[1] - e[0], revival = 2.0 * std::numbers::pi / gap;
  const auto mixed = quantum::normalize(quantum::ket(first.value().add(second.value()), h.spaces()));
  const auto t = vec({0.0, revival / 4.0, revival / 2.0, revival});
  out.writeln("gap = ", gap, ", revival time 2 pi / gap = ", revival);
  out.writeln("t / revival time            = ", flat(t.div(revival)));
  out.writeln("overlap with the start      = ", flat(quantum::fidelity(mixed, quantum::schrod(h, mixed, t))));
  out.writeln("energy at every time        = ", flat(quantum::expect(h, quantum::schrod(h, mixed, t))), " (the mean of ", e[0], " and ", e[1], " is ", 0.5 * (e[0] + e[1]), ")");
}

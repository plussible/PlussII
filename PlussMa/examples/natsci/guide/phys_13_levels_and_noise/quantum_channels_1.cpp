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
  // two noise channels, each given by its Kraus operators: with probability p the spin is flipped (X), or its phase is flipped (Z)
  const auto bit_flip = [](double p) { return quantum::channel({times(std::sqrt(1.0 - p), identity2()), times(std::sqrt(p), pauli_x())}); };
  const auto phase_flip = [](double p) { return quantum::channel({times(std::sqrt(1.0 - p), identity2()), times(std::sqrt(p), pauli_z())}); };
  const auto zero = quantum::ket(cx({1, 0}, {0, 0}, {2}));
  const auto plus_state = quantum::normalize(quantum::ket(cx({1, 1}, {0, 0}, {2})));
  const auto p0 = quantum::op(cx({1, 0, 0, 0}, {0, 0, 0, 0}, {2, 2}));
  for (double p : {0.0, 0.1, 0.3, 0.5}) {
    const auto a = quantum::apply(bit_flip(p), zero), b = quantum::apply(bit_flip(p), plus_state);
    const auto c = quantum::apply(phase_flip(p), zero), d = quantum::apply(phase_flip(p), plus_state);
    out.writeln("p = ", p);
    out.writeln("  bit flip,   |0>: population of |0> ", flat(quantum::expect(p0, a)), ", purity ", flat(quantum::purity(a)), "   |+>: fidelity ", flat(quantum::fidelity(plus_state, b)), ", purity ", flat(quantum::purity(b)));
    out.writeln("  phase flip, |0>: population of |0> ", flat(quantum::expect(p0, c)), ", purity ", flat(quantum::purity(c)), "   |+>: fidelity ", flat(quantum::fidelity(plus_state, d)), ", purity ", flat(quantum::purity(d)));
  }
}

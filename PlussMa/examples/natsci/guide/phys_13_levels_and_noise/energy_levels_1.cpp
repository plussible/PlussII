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
  // two spins coupled by H = X X + Y Y + Z Z: the Heisenberg interaction with strength 1
  const auto h = plus(plus(quantum::tensor(pauli_x(), pauli_x()), quantum::tensor(pauli_y(), pauli_y())), quantum::tensor(pauli_z(), pauli_z()));
  const auto levels = quantum::spectrum(h);
  out.writeln("energy levels = ", flat(levels.values));
  // the lowest level is the singlet; ground() returns it directly
  const auto lowest = quantum::ground(h);
  out.writeln("energy of the ground state = ", flat(quantum::expect(h, lowest)));
  out.writeln("amplitudes |00>, |01>, |10>, |11> (real part) = ", flat(lowest.value().real()), " up to a phase");
  out.writeln("probabilities                               = ", flat(quantum::prob(lowest)));
  // one spin of the singlet is a completely mixed state: its entropy is one bit
  const auto one_spin = quantum::partial_trace(quantum::density(lowest), {0});
  out.writeln("entropy of one spin = ", flat(quantum::entropy(one_spin)), " bit, purity = ", flat(quantum::purity(one_spin)));
  out.writeln("H is Hermitian: ", quantum::is_herm(h).item<bool>() ? "yes" : "no");
}

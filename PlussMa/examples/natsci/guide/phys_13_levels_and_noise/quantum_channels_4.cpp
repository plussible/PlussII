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
  // Kraus operators must satisfy sum K^dagger K = 1; a probability p entered as an amplitude breaks that
  try { (void)quantum::channel({times(0.9, identity2()), times(0.1, pauli_x())}); } catch (const pluss::Error &e) { out.writeln("amplitudes 0.9 and 0.1: ", e.message()); }
  // a Hamiltonian that is not Hermitian has no real energy levels
  const auto skew = quantum::op(cx({0, 1, 0, 0}, {0, 0, 0, 0}, {2, 2}));
  try { (void)quantum::spectrum(skew); } catch (const pluss::Error &e) { out.writeln("spectrum of a non-Hermitian operator: ", e.message()); }
  try { (void)quantum::ground(skew); } catch (const pluss::Error &e) { out.writeln("ground state of it: ", e.message()); }
  // an unnormalised state is not a state
  const auto big = quantum::ket(cx({2, 0}, {0, 0}, {2}));
  out.writeln("norm of the ket (2, 0) = ", flat(quantum::norm(big)));
  try { (void)quantum::fidelity(big, quantum::ket(cx({1, 0}, {0, 0}, {2}))); } catch (const pluss::Error &e) { out.writeln("fidelity of it with |0>: ", e.message()); }
  // a spin and a pair of spins are different Hilbert spaces: the sizes are given when the ket is built
  const auto pair = quantum::ket(cx({1, 0, 0, 0}, {0, 0, 0, 0}, {4}), {2, 2});
  const auto spin = quantum::ket(cx({1, 0}, {0, 0}, {2}), {2});
  try { (void)quantum::fidelity(spin, pair); } catch (const pluss::Error &e) { out.writeln("fidelity of a spin and a pair: ", e.message()); }
  // a channel written for one spin applied to a pair
  const auto flip = quantum::channel({times(std::sqrt(0.9), identity2()), times(std::sqrt(0.1), pauli_x())});
  try { (void)quantum::apply(flip, pair); } catch (const pluss::Error &e) { out.writeln("one-spin channel on a pair: ", e.message()); }
}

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
  // a Hamiltonian with a complex off-diagonal term that is not matched by its conjugate is not Hermitian
  const auto skew = quantum::op(cx({0, 1, 0, 0}, {0, 0, 0, 0}, {2, 2}));
  out.writeln("is_herm: ", quantum::is_herm(skew).item<bool>() ? "yes" : "no");
  try { (void)quantum::spectrum(skew); } catch (const pluss::Error &e) { out.writeln("spectrum: ", e.message()); }
  try { (void)quantum::ground(skew); } catch (const pluss::Error &e) { out.writeln("ground: ", e.message()); }
  // an operator for one spin and a state of two spins: the sizes are given when the objects are built, and they must agree
  const auto pair = quantum::ket(cx({1, 0, 0, 0}, {0, 0, 0, 0}, {4}), {2, 2});
  try { (void)quantum::expect(pauli_z(), pair); } catch (const pluss::Error &e) { out.writeln("Z on a pair: ", e.message()); }
  // the operator built for the pair: Z on the first spin, identity on the second
  const auto z_first = quantum::tensor(pauli_z(), identity2());
  out.writeln("Z on the first spin of |00> = ", flat(quantum::expect(z_first, quantum::ket(cx({1, 0, 0, 0}, {0, 0, 0, 0}, {4}), {2, 2}))));
  // a degenerate ground level: any state in it is a ground state, and ground() returns just one of them
  const auto h = quantum::tensor(quantum::tensor(pauli_z(), pauli_z()), identity2());
  const auto g = quantum::ground(quantum::op(h.value().mul(-1.0), h.spaces()));
  out.writeln("levels of -Z Z (x) 1: ", flat(quantum::spectrum(quantum::op(h.value().mul(-1.0), h.spaces())).values));
  out.writeln("probabilities of the ground state returned: ", flat(quantum::prob(g)));
}

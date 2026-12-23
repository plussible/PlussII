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

// a chain of three spins in a transverse field: H = -(Z Z + Z Z) - h (X + X + X)
static quantum::Op chain(double field) {
  const auto I = identity2(), X = pauli_x(), Z = pauli_z();
  const auto zz01 = quantum::tensor(quantum::tensor(Z, Z), I), zz12 = quantum::tensor(quantum::tensor(I, Z), Z);
  const auto x0 = quantum::tensor(quantum::tensor(X, I), I), x1 = quantum::tensor(quantum::tensor(I, X), I), x2 = quantum::tensor(quantum::tensor(I, I), X);
  return plus(times(-1.0, plus(zz01, zz12)), times(-field, plus(plus(x0, x1), x2)));
}
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto x_total = plus(plus(quantum::tensor(quantum::tensor(pauli_x(), identity2()), identity2()), quantum::tensor(quantum::tensor(identity2(), pauli_x()), identity2())), quantum::tensor(quantum::tensor(identity2(), identity2()), pauli_x()));
  for (double field : {0.0, 0.5, 1.0, 2.0, 5.0}) {
    const auto h = chain(field);
    const auto levels = flat(quantum::spectrum(h).values);
    const auto g = quantum::ground(h);
    out.writeln("field ", field, ": ground energy ", levels[0], ", gap to the next level ", levels[1] - levels[0], ", mean X per spin ", flat(quantum::expect(x_total, g))[0] / 3.0);
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sy = quantum::op(C(pluss::series::make({{0.0, 0.0}, {0.0, 0.0}}), pluss::series::make({{0.0, -1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto eye2 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}})));
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));        // (|0> + |1>) / sqrt 2
  const auto bell = quantum::ket(R(pluss::series::make({s, 0.0, 0.0, s})), {2, 2});  // (|00> + |11>) / sqrt 2
  out.print_defaults(PrintOptions{}.fixed(4));
  const double p = 0.2;
  const auto k0 = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, 1.0}}).mul(std::sqrt(1.0 - p))));
  const auto k1 = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}}).mul(std::sqrt(p))));
  const auto flip = quantum::channel({k0, k1});
  out.writeln("rho of |+> after the channel =", flat(quantum::apply(flip, quantum::density(plus)).value().real()), " (the bit flip leaves |+> unchanged)");
  const auto y = quantum::ket(C(pluss::series::make({s, 0.0}), pluss::series::make({0.0, s})));
  out.writeln("rho of (|0> + i|1>)/sqrt 2 after the channel: imaginary parts =", flat(quantum::apply(flip, quantum::density(y)).value().imag()));
}

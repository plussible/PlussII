#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <functional>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };  // a real array as complex amplitudes
  const auto C = [](const pluss::Series &re, const pluss::Series &im) { return pluss::series::complex(re, im); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  const double s = std::sqrt(0.5);
  const auto sx = quantum::op(R(pluss::series::make({{0.0, 1.0}, {1.0, 0.0}})));
  const auto sz = quantum::op(R(pluss::series::make({{1.0, 0.0}, {0.0, -1.0}})));
  const auto lowering = quantum::op(R(pluss::series::make({{0.0, 1.0}, {0.0, 0.0}})));  // |0><1|: takes the excited level |1> down to |0>
  const auto zero = quantum::ket(R(pluss::series::make({1.0, 0.0})));    // |0>
  const auto one = quantum::ket(R(pluss::series::make({0.0, 1.0})));     // |1>
  const auto plus = quantum::ket(R(pluss::series::make({s, s})));
  out.print_defaults(PrintOptions{}.fixed(6));
  const double kappa = 0.25;
  const auto h = quantum::op(sz.value().mul(0.0));
  const auto collapse = std::vector<quantum::Op>{quantum::op(sz.value().mul(std::sqrt(kappa)))};
  const auto times = vec({0.0, 1.0, 2.0, 4.0});
  quantum::SolveOptions options;
  options.steps_per_span = 64;
  const auto rho = quantum::lindblad(h, quantum::density(plus), times, collapse, options);
  out.writeln("coherence  =", flat(rho.value().real().select(-2, 0).select(-1, 1)));
  out.writeln("0.5 exp(-2 kappa t) =", flat(times.mul(-2.0 * kappa).exp().mul(0.5)));
  out.writeln("populations stay =", flat(rho.value().real().select(-2, 0).select(-1, 0)));
}

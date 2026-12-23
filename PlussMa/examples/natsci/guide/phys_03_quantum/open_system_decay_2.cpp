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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // dephasing: a superposition (|0> + |1>) / sqrt 2 loses its coherence at rate gamma without losing any energy
  const double r = 1.0 / std::sqrt(2.0), gamma = 0.5;
  const auto plus = quantum::ket(cx({r, r}, {0.0, 0.0}, {2}));
  const auto no_field = quantum::op(cx({0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto sz = quantum::op(cx({std::sqrt(gamma / 2.0), 0.0, 0.0, -std::sqrt(gamma / 2.0)}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));   // sqrt(gamma / 2) sigma_z
  const auto sx = quantum::op(cx({0.0, 1.0, 1.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto times = vec({0.0, 1.0, 2.0, 4.0, 8.0});
  const auto states = quantum::lindblad(no_field, quantum::density(plus), times, {sz});
  out.writeln("time                           ", flat(times));
  out.writeln("<sigma_x> (the coherence)      ", flat(quantum::expect(sx, states).real()));
  out.writeln("exact exp(-gamma t)            ", std::vector<double>{1.0, std::exp(-gamma), std::exp(-2 * gamma), std::exp(-4 * gamma), std::exp(-8 * gamma)});
  out.writeln("purity                         ", flat(quantum::purity(states)));
}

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
  // a two-level atom, starting in its lower level |0>, driven by a field: H = (omega / 2) sigma_x with omega = 2
  const auto lower = quantum::ket(cx({1.0, 0.0}, {0.0, 0.0}, {2}));
  const auto sigma_x = quantum::op(cx({0.0, 1.0, 1.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto sigma_z = quantum::op(cx({1.0, 0.0, 0.0, -1.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const double omega = 2.0;
  const auto hamiltonian = quantum::op(sigma_x.value().mul(omega / 2.0));

  const auto times = vec({0.0, 0.5, 1.0, 1.5, std::numbers::pi / 2.0, std::numbers::pi});
  const auto states = quantum::schrod(hamiltonian, lower, times);
  const auto upper_probability = quantum::prob(states).select(-1, 1);
  out.writeln("time                          ", flat(times));
  out.writeln("probability of the upper level ", flat(upper_probability));
  std::vector<double> exact;
  for (double t : flat(times)) exact.push_back(std::pow(std::sin(omega * t / 2.0), 2));
  out.writeln("exact sin^2(omega t / 2)       ", exact);
  out.writeln("norm of the state              ", flat(quantum::norm(states)));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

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
  // a Hamiltonian must equal its own conjugate transpose. Here the two off-diagonal entries differ (1 and 0.5), so the evolution does not conserve probability
  const auto lower = quantum::ket(cx({1.0, 0.0}, {0.0, 0.0}, {2}));
  const auto times = vec({0.0, 1.0, 2.0, 3.0});
  const auto good = quantum::op(cx({0.0, 1.0, 1.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto bad = quantum::op(cx({0.0, 1.0, 0.5, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  out.writeln("norm, Hermitian Hamiltonian     ", flat(quantum::norm(quantum::schrod(good, lower, times))));
  try {
    out.writeln("norm, non-Hermitian Hamiltonian ", flat(quantum::norm(quantum::schrod(bad, lower, times))));
  } catch (const pluss::Error &e) {
    out.writeln("non-Hermitian Hamiltonian: ", e.message());
  }
}

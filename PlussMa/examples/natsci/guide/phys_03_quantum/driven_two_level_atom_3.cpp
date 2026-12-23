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
  // two atoms in the entangled state (|00> + |11>) / sqrt 2: each alone is a completely mixed state
  const double r = 1.0 / std::sqrt(2.0);
  // the second argument says the four amplitudes describe two two-level systems, so that one of them can be traced out
  const auto bell = quantum::ket(cx({r, 0.0, 0.0, r}, {0.0, 0.0, 0.0, 0.0}, {4}), {2, 2});
  const auto pair = quantum::density(bell);
  out.writeln("purity of the pair                = ", flat(quantum::purity(pair)));
  const auto first = quantum::partial_trace(pair, {0});
  out.writeln("purity of one atom                = ", flat(quantum::purity(first)));
  out.writeln("entropy of one atom (bits)        = ", flat(quantum::entropy(first)));
  // a product state has no entanglement
  const auto zero = quantum::ket(cx({1.0, 0.0}, {0.0, 0.0}, {2}));
  const auto product = quantum::density(quantum::tensor(zero, zero));
  out.writeln("entropy of one atom of |00>       = ", flat(quantum::entropy(quantum::partial_trace(product, {0}))));
  // the overlap between the entangled pair and the product state
  out.writeln("fidelity of the pair with |00>    = ", flat(quantum::fidelity(quantum::tensor(zero, zero), pair)));
}

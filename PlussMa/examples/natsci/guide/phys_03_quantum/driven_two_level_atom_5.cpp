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
  // a ket of four amplitudes is one four-level system unless you say it is two two-level atoms. partial_trace keeps the subsystems you name, so keeping subsystem 0 of a single system keeps all of it
  const double r = 1.0 / std::sqrt(2.0);
  const auto amplitudes = cx({r, 0.0, 0.0, r}, {0.0, 0.0, 0.0, 0.0}, {4});
  const auto one_system = quantum::density(quantum::ket(amplitudes));
  out.writeln("no subsystem sizes: purity of what is kept ", flat(quantum::purity(quantum::partial_trace(one_system, {0}))));
  const auto two_atoms = quantum::density(quantum::ket(amplitudes, {2, 2}));
  out.writeln("sizes {2, 2}: purity of atom 0 ", flat(quantum::purity(quantum::partial_trace(two_atoms, {0}))));
  try {
    quantum::partial_trace(one_system, {1});
  } catch (const pluss::Error &e) {
    out.writeln("asking for atom 1 of the single system: ", e.message());
  }
}

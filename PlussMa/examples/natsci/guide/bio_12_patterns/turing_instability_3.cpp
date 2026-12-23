#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace turing = biology::spatial::turing;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the dispersion relation: the growth rate of a ripple of wavenumber k, for Schnakenberg kinetics with an inhibitor 20 times faster
  const turing::Schnakenberg model{.a = 0.1, .b = 0.9};
  const auto jac = model.jacobian(vec({0.0}));
  const auto k2 = vec({0.0, 0.1, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0});
  const auto da = vec({1.0}), db = vec({20.0});
  out.writeln("k^2                   ", flat(k2));
  out.writeln("growth rate           ", flat(turing::growth_rate(jac, da, db, k2)));
  out.writeln("det(J - k^2 D)        ", flat(turing::determinant_of_perturbation(jac, da, db, k2)));
  // for three or more species: how many eigenvalues of J - k^2 D have a positive real part. The third species is inert.
  const auto three = vec({0.8, 1.0, 0.0, -2.0, -1.2, 0.0, 0.0, 0.0, -1.0}).reshape({3, 3});
  const auto diffusion = vec({1.0, 20.0, 1.0});
  for (double k2 : {0.0, 0.3, 3.0})
    out.writeln("k^2 = ", k2, ": unstable modes = ", flat(turing::unstable_modes(three, diffusion, vec({k2}))));
}

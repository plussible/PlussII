#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace turing = biology::spatial::turing;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto like = vec({0.0});
  const turing::Brusselator model{.a = 1.0, .b = 1.8};
  const auto jac = model.jacobian(like);
  // swapping the diffusion coefficients (activator faster than inhibitor) removes the pattern
  for (auto [da, db] : std::vector<std::pair<double, double>>{{0.05, 1.0}, {1.0, 0.05}}) {
    const auto c = turing::turing_conditions(jac, vec({da}), vec({db}));
    out.writeln("activator ", da, ", inhibitor ", db, ": pattern forms = ", flat(c.turing_unstable.to(pluss::ScalarType::Float64)));
  }
  // growth_rate takes k squared: a wavelength 2 pi / k = 2 pi / 1.5 is k^2 = 2.1, not k = 1.5
  const double k = 1.5;
  out.writeln("growth rate with k^2 = k (wrong) and k^2 = k*k: ", flat(turing::growth_rate(jac, vec({0.05}), vec({1.0}), vec({k, k * k}))));
  // a Hopf-unstable state (trace of J positive) is not a Turing instability
  const turing::Brusselator hopf{.a = 1.0, .b = 3.0};
  const auto c = turing::turing_conditions(hopf.jacobian(like), vec({0.05}), vec({1.0}));
  out.writeln("b = 3: stable without diffusion = ", flat(c.stable_without_diffusion.to(pluss::ScalarType::Float64)), ", pattern forms = ", flat(c.turing_unstable.to(pluss::ScalarType::Float64)));
}

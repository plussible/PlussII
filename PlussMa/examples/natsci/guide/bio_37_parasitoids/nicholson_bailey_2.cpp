#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace parasitoid = biology::population::parasitoid;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // aggregation of attacks stabilises: negative binomial escape (1 + aP/k)^-k, with small k meaning strongly clumped attacks
  const double lambda = 2.0, a = 0.05, c = 1.0;
  for (double k : {100.0, 2.0, 1.2, 0.8, 0.5, 0.2}) {
    const auto eq = parasitoid::negative_binomial_equilibrium(lambda, a, c, k, vec({0.0}));
    const auto f = [&](const pluss::Series &s) { return parasitoid::negative_binomial(s, lambda, a, c, k); };
    const auto rho = parasitoid::spectral_radius(parasitoid::jacobian(f, eq));
    out.writeln("k = ", k, ": equilibrium ", flat(eq), ", spectral radius ", flat(rho)[0], flat(rho)[0] < 1.0 ? "  stable" : "  unstable");
  }
}

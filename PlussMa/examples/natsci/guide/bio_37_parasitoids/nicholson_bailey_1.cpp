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
  // Nicholson-Bailey: hosts reproduce at rate lambda, parasitoids search with area a and lay c eggs per host found
  const double lambda = 2.0, a = 0.05, c = 1.0;
  const auto eq = parasitoid::nicholson_bailey_equilibrium(lambda, a, c, vec({0.0}));
  out.writeln("coexistence point (hosts, parasitoids) = ", flat(eq));
  const auto f = [&](const pluss::Series &s) { return parasitoid::nicholson_bailey(s, lambda, a, c); };
  const auto J = parasitoid::jacobian(f, eq);
  out.writeln("spectral radius of the Jacobian = ", flat(parasitoid::spectral_radius(J))[0]);
  // start 1% away from the point and follow the host density
  auto s = eq.mul(vec({1.01, 1.0}));
  for (int t = 0; t <= 60; ++t) {
    if (t % 10 == 0) out.writeln("generation ", t, ": hosts ", flat(s)[0], ", parasitoids ", flat(s)[1]);
    s = f(s);
  }
}

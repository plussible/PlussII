#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace stability = common::stability;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the predator-prey centre: the Jacobian at the coexistence point of Lotka-Volterra has eigenvalues +-i sqrt(a c)
  const auto centre = stability::unstable_modes(mat({{0.0, -1.0}, {1.0, 0.0}}));
  out.writeln("predator-prey centre:   unstable = ", flat(centre.unstable), "  marginal = ", flat(centre.marginal));
  // Lorenz at the origin with s = 10, r = 28, b = 8/3
  const double s = 10.0, r = 28.0, b = 8.0 / 3.0;
  const auto lorenz = stability::unstable_modes(mat({{-s, s, 0.0}, {r, -1.0, 0.0}, {0.0, 0.0, -b}}));
  out.writeln("Lorenz origin, r = 28:  unstable = ", flat(lorenz.unstable), "  marginal = ", flat(lorenz.marginal));
  // a whole batch of Jacobians in one call: [3, 2, 2]
  const auto batch = pluss::series::make(std::vector<double>{-1, 0, 0, -2,   1, 0, 0, 2,   0, 1, -1, 0}, {3, 2, 2}).to(pluss::ScalarType::Float64);
  const auto many = stability::unstable_modes(batch);
  out.writeln("sink, source, centre:   unstable = ", flat(many.unstable), "  marginal = ", flat(many.marginal));
}

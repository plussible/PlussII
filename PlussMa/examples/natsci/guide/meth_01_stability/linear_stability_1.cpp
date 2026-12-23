#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace stability = common::stability;
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // Brusselator with A = 1, B = 3 at its steady state (A, B/A): the Jacobian is [[B - 1, A^2], [-B, -A^2]]
  const auto jac = mat({{2.0, 1.0}, {-3.0, -1.0}});
  const auto poly = stability::characteristic_polynomial(jac);
  out.writeln("det(lambda I - J) coefficients c0..c2 = ", flat(poly));
  const auto r = stability::routh(poly);
  out.writeln("first column of the Routh array        = ", flat(r.first_column));
  out.writeln("eigenvalues with Re > 0                = ", flat(r.unstable), ", marginal = ", flat(r.marginal));
  const auto direct = stability::unstable_modes(jac);
  out.writeln("unstable_modes(J) gives the same count = ", flat(direct.unstable));
}

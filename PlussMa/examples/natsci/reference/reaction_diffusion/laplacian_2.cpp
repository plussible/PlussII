#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 64;
  const double length = 2.0, pi = std::acos(-1.0);
  const auto neumann = sp::box({n}, {length});
  const auto dirichlet = sp::box({n}, {length}, sp::Boundary::Dirichlet);
  const double h = neumann.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * pi * h / length), 2);
  const auto c = x.mul(pi / length).cos(), s = x.mul(pi / length).sin();
  out.writeln("Neumann:   largest error =", sp::laplacian(c, neumann).sub(c.mul(eigenvalue)).abs().amax().item<double>());
  out.writeln("Dirichlet: largest error =", sp::laplacian(s, dirichlet).sub(s.mul(eigenvalue)).abs().amax().item<double>());
}

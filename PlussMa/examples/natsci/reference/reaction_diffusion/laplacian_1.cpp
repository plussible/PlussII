#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 64;
  const double length = 2.0, pi = std::acos(-1.0);
  const auto g = sp::box({n}, {length}, sp::Boundary::Periodic);
  const double h = g.axes[0].spacing(), k = 2.0 * pi / length;
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto u = x.mul(k).sin();
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * k * h), 2);
  out.writeln("largest |lap u - eigenvalue u| =", sp::laplacian(u, g).sub(u.mul(eigenvalue)).abs().amax().item<double>());
  out.print_defaults(PrintOptions{}.fixed(5));
  out.writeln("discrete eigenvalue =", eigenvalue, " continuous -k^2 =", -k * k);
}

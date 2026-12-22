#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double lx = 2.0, ly = 3.0, pi = std::acos(-1.0);
  const auto g = sp::box({20, 30}, {lx, ly}, sp::Boundary::Periodic);
  const double hx = g.axes[0].spacing(), hy = g.axes[1].spacing(), kx = 2.0 * pi / lx, ky = 2.0 * pi / ly;
  const auto x = pluss::series::arange(0, 20, 1, pluss::ScalarType::Float64).add(0.5).mul(hx).unsqueeze(-1);
  const auto y = pluss::series::arange(0, 30, 1, pluss::ScalarType::Float64).add(0.5).mul(hy).unsqueeze(0);
  const auto amplitude = pluss::make_series({1.0, 2.0, 5.0}).reshape({3, 1, 1});
  const auto u = x.mul(kx).sin().mul(y.mul(ky).sin()).unsqueeze(0).mul(amplitude);
  const double eigenvalue = -4.0 / (hx * hx) * std::pow(std::sin(0.5 * kx * hx), 2) - 4.0 / (hy * hy) * std::pow(std::sin(0.5 * ky * hy), 2);
  const auto lap = sp::laplacian(u, g);
  out.writeln("shape =", lap.sizes());
  out.writeln("largest error =", lap.sub(u.mul(eigenvalue)).abs().amax().item<double>());
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const std::int64_t n = 40;
  const double length = 2.0, pi = std::acos(-1.0), t = 0.5;
  const auto g = sp::box({n}, {length});
  const double h = g.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto mode = x.mul(pi / length).cos();
  const auto u0 = pluss::series::pile({mode, mode}, 0);
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * pi * h / length), 2);
  const auto u = sp::integrate(u0, pluss::make_series({0.2, 1.0}), g, sp::Reaction{}, 0.0, t, 400);
  out.writeln("decay factors =", u.div(u0).select(1, 5).items<double>());
  out.writeln("closed        =", std::vector<double>{std::exp(0.2 * eigenvalue * t), std::exp(1.0 * eigenvalue * t)});
}

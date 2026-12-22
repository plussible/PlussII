#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const std::int64_t n = 80;
  const auto g = sp::box({n}, {2.0});
  const double h = g.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto u0 = x.sub(1.0).div(0.1).square().neg().exp().unsqueeze(0);
  const auto u = sp::integrate(u0, pluss::make_series({0.1}), g, sp::Reaction{}, 0.0, 1.0, 1000);
  out.writeln("total before =", u0.sum().item<double>() * h, " after =", u.sum().item<double>() * h);
  out.writeln("peak before =", u0.amax().item<double>(), " after =", u.amax().item<double>());
}

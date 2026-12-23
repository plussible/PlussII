#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace maps = biology::population::maps;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // Lyapunov exponent = long-run average of log|f'(x)|: negative for a stable cycle, positive for chaos
  const auto r = vec({1.5, 2.2, 2.55, 2.8, 3.0});
  const auto f = [&](const pluss::Series &x) { return maps::ricker(x, r); };
  const auto df = [&](const pluss::Series &x) { return maps::ricker_derivative(x, r); };
  const auto start = vec({0.2, 0.2, 0.2, 0.2, 0.2});
  out.writeln("growth rates r   = ", flat(r));
  out.writeln("Lyapunov exponent = ", flat(maps::lyapunov(f, df, start, 1000, 20000)));
  // the same for the Beverton-Holt map, which can never be chaotic
  const auto bh = [](const pluss::Series &x) { return maps::beverton_holt(x, 8.0); };
  const auto dbh = [](const pluss::Series &x) { return maps::beverton_holt_derivative(x, 8.0); };
  out.writeln("Beverton-Holt (R0 = 8) exponent = ", flat(maps::lyapunov(bh, dbh, vec({0.2}), 1000, 20000)));
}

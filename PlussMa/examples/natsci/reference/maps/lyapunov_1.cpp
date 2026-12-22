#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.83, 3.9, 4.0});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto df = [&](const pluss::Series &x) { return maps::logistic_derivative(x, r); };
  out.writeln("r      =", r.items<double>());
  out.writeln("lambda =", maps::lyapunov(f, df, r.mul(0.0).add(0.3123), 1000, 20000).items<double>());
  out.writeln("ln|2 - 2.8| =", std::log(0.8), " ln 2 =", std::log(2.0));
}

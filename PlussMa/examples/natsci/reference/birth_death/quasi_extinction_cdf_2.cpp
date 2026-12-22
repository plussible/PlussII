#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = pluss::make_series({1.0, 5.0, 20.0, 100.0, 1000.0});
  const auto one = t.mul(0.0).add(1.0);
  const auto p = bd::quasi_extinction_cdf(one.mul(0.05), one.mul(0.04), one.mul(std::log(5.0)), t);
  out.writeln("t =", t.items<double>());
  out.writeln("P =", p.items<double>());
  out.writeln("ultimate =", std::exp(-2.0 * 0.05 * std::log(5.0) / 0.04));
}

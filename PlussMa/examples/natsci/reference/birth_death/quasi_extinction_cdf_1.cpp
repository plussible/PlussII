#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto one = pluss::make_series({1.0});
  const auto p = bd::quasi_extinction_cdf(one.mul(0.275), one.mul(0.25), one.mul(std::log(5.0)), one.mul(2.0));
  out.writeln("P =", p.items<double>());
}

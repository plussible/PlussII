#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto one = pluss::make_series({1.0});
  const auto t = pluss::make_series({10.0, 100.0, 1000.0});
  const auto ones = t.mul(0.0).add(1.0);
  out.writeln("P(t = 10, 100, 1000) =", bd::quasi_extinction_cdf(ones.mul(-0.05), ones.mul(0.04), ones.mul(std::log(5.0)), t).items<double>());
  try {
    bd::quasi_extinction_cdf(one, one.mul(0.0), one, one);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto g = sp::box({40}, {2.0});
  const sp::Reaction growth = [](const pluss::Series &u) { return u.mul(u.neg().add(1.0)).mul(1.5); };
  const auto u0 = pluss::make_series({0.1}).expand({1, 40}).contiguous();
  const auto u = sp::integrate(u0, pluss::make_series({0.3}), g, growth, 0.0, 2.0, 500);
  out.writeln("field =", u.select(1, 0).reshape({-1}).select(0, 0), " closed =", 1.0 / (1.0 + 9.0 * std::exp(-3.0)));
}

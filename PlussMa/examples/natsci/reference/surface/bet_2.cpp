#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.sci(3));
  const auto x = pluss::series::make({0.1, 0.3, 0.6, 0.9});
  const double c = 50.0;
  auto numerator = pluss::series::zeros_like(x), denominator = pluss::series::zeros_like(x);
  for (int i = 1; i <= 3; ++i) {
    numerator = numerator.add(x.pow(static_cast<double>(i - 1)).mul(static_cast<double>(i)));
    denominator = denominator.add(x.pow(static_cast<double>(i)));
  }
  const auto sum = x.mul(c).mul(numerator).div(denominator.mul(c).add(1.0));
  const auto q = chemistry::surface::bet(x, c, 3.0);
  out.writeln("closed form =", flat(q));
  out.writeln("direct sum  =", flat(sum));
  out.writeln("largest difference =", flat(q.sub(sum).abs().amax())[0]);
}

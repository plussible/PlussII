#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double g = 0.5;
  const auto matrix_fn = [&](const pluss::Series &theta) {
    const auto s = theta.slice(-1, 0, 1, 1), f = theta.slice(-1, 1, 2, 1);
    const auto z = s.mul(0.0);
    return pluss::series::pile({pluss::series::unite({z, f}, -1), pluss::series::unite({s, z.add(g)}, -1)}, -2);
  };
  const auto grad = demo::lambda_gradient(matrix_fn, pluss::make_series({0.4, 1.2}));
  const double root = std::sqrt(g * g + 4.0 * 0.4 * 1.2);
  out.writeln("gradient =", grad.items<double>());
  out.writeln("exact    =", std::vector<double>{1.2 / root, 0.4 / root});
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto matrix_fn = [](const pluss::Series &theta) {
    const auto s = theta.slice(-1, 0, 1, 1), f = theta.slice(-1, 1, 2, 1);
    const auto z = s.mul(0.0);
    return pluss::series::pile({pluss::series::unite({z, f}, -1), pluss::series::unite({s, z.add(0.5)}, -1)}, -2);
  };
  const auto theta = pluss::make_series({0.4, 1.2});
  out.writeln("default step 1e-6 =", demo::lambda_gradient(matrix_fn, theta).items<double>());
  out.writeln("step 1e-4         =", demo::lambda_gradient(matrix_fn, theta, 1e-4).items<double>());
}

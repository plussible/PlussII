#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto matrix_fn = [](const pluss::Series &theta) {
    const auto s = theta.slice(-1, 0, 1, 1), f = theta.slice(-1, 1, 2, 1);
    const auto z = s.mul(0.0);
    return pluss::series::pile({pluss::series::unite({z, f, f.mul(2.0)}, -1), pluss::series::unite({s, z.add(0.3), z}, -1), pluss::series::unite({z, s.mul(0.5), z.add(0.8)}, -1)}, -2);
  };
  const auto grad = demo::lambda_gradient(matrix_fn, pluss::make_series({0.4, 1.5}));
  out.writeln("d lambda / d (survival, fertility) =", grad.items<double>());
}

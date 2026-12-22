#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto plain = demo::tuljapurkar(matrices, prob);
  const auto scaled = demo::tuljapurkar(matrices, prob, true);
  out.writeln("tau^2 plain  =", plain.tau2.item<double>());
  out.writeln("tau^2 scaled =", scaled.tau2.item<double>(), " ratio =", scaled.tau2.div(plain.tau2).item<double>());
}

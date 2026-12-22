#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto same = pluss::series::pile({matrices.select(0, 0), matrices.select(0, 0)}, 0);
  const demo::Environment env{.matrices = same, .prob = prob};
  const auto sim = demo::simulate_growth(env, 200, 50, 1);
  out.writeln("simulated =", sim.mean, " +/-", sim.standard_error);
  out.writeln("ln lambda =", st::dominant(matrices.select(0, 0)).lambda.log().item<double>());
}

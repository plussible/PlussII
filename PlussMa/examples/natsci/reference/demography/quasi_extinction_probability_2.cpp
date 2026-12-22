#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto good = pluss::make_series({0.0, 1.8, 3.2,  0.5, 0.3, 0.0,  0.0, 0.6, 0.8});
  const auto bad = pluss::make_series({0.0, 0.6, 1.2,  0.3, 0.2, 0.0,  0.0, 0.4, 0.7});
  const auto matrices = pluss::series::pile({good.reshape({3, 3}), bad.reshape({3, 3})}, 0);
  const auto prob = pluss::make_series({0.3, 0.7});
  const demo::Environment env{.matrices = matrices, .prob = prob};
  const auto paths = demo::simulate_paths(env, pluss::make_series({4.0, 2.0, 1.0}), 20, 4000, 11);
  out.writeln("times     = 5, 10, 15, 20");
  for (double threshold : {4.0, 6.0, 8.0})
    out.writeln("threshold =", threshold, " risk =", demo::quasi_extinction_probability(paths, threshold).slice(0, 5, 21, 5).items<double>());
}

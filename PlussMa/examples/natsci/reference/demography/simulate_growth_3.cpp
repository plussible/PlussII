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
  const auto prob = pluss::make_series({0.6, 0.4});
  const auto chain = pluss::make_series({0.9, 0.1, 0.15, 0.85}).reshape({2, 2});
  const auto stationary = pluss::make_series({0.6, 0.4});
  const demo::Environment iid{.matrices = matrices, .prob = stationary};
  const demo::Environment markov{.matrices = matrices, .prob = stationary, .transition = chain};
  const auto a = demo::simulate_growth(iid, 400, 2000, 7);
  const auto b = demo::simulate_growth(markov, 400, 2000, 7);
  out.writeln("independent =", a.mean, " +/-", a.standard_error);
  out.writeln("persistent  =", b.mean, " +/-", b.standard_error);
}

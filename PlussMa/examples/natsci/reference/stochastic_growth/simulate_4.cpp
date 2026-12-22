#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto drift = [](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0); };
  try {
    sg::simulate(drift, drift, pluss::make_series({0.0}), 1.0, 0, 8);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

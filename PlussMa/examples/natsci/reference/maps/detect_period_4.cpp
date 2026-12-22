#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto orbit = maps::attractor(f, pluss::make_series({0.3}), 100, 8);
  try {
    maps::detect_period(orbit, 8, 1e-9);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

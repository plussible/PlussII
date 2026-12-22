#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  try {
    maps::attractor(f, pluss::make_series({0.3}), 10, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

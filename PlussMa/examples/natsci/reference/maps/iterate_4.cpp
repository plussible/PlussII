#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 2.8); };
  try {
    maps::iterate(f, pluss::make_series({0.3}), -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

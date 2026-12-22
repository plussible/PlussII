#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    ch::make(pluss::make_series({1.0, 2.0}), pluss::make_series({0.5}), pluss::make_series({0.25}), pluss::make_series({0.01}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    ch::make(pluss::make_series({-1.0}), pluss::make_series({0.5}), pluss::make_series({0.25}), pluss::make_series({0.01}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

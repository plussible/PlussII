#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    st::leslie(pluss::make_series({0.0, 1.0, 2.0}), pluss::make_series({0.5, 1.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    st::leslie(pluss::make_series({0.0, 1.0, 2.0}), pluss::make_series({0.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

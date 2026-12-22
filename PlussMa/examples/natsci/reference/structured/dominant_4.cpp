#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    st::dominant(pluss::make_series({0.0, 1.0, -0.5, 0.0}).reshape({2, 2}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

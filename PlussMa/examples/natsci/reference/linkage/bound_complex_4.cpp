#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    lk::bound_complex(pluss::make_series({1.0}), pluss::make_series({-0.5}), pluss::make_series({6.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

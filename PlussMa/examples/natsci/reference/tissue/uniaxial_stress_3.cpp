#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    tis::uniaxial_stress(tis::neo_hookean(40.0), pluss::make_series({1.2, -0.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

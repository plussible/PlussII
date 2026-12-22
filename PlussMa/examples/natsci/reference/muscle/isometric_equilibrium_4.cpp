#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    mus::isometric_equilibrium(pluss::make_series({1.5}), pluss::make_series({0.3}), mus::Params{});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

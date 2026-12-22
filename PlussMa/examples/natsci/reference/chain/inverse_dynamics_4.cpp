#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  try {
    ch::inverse_dynamics(limb, pluss::make_series({0.0}), pluss::make_series({0.0}), pluss::make_series({0.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

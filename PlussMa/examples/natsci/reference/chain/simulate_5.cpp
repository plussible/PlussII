#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // a point mass of 1 kg at the end of a massless 1 m link: centre of mass at the end, no inertia about it
  const auto bob = ch::make(pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({0.0}));
  const auto passive = [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); };
  try {
    ch::simulate(bob, passive, pluss::make_series({0.0}), pluss::make_series({0.0}), 1.0, 0.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

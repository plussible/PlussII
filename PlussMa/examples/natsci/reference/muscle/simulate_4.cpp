#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const mus::Params p;
  const auto one = pluss::make_series({1.0});
  try {
    mus::simulate(p, [&](double) { return one; }, [&](double) { return one.mul(0.3); }, [&](double) { return one.mul(0.0); }, one.mul(0.01), one.mul(0.0), 1.0, 0.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  try {
    st::project(m, pluss::make_series({1.0, 0.0, 0.0, 0.0}), -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    growth::gompertz(pluss::make_series({0.0}), 0.7, 10.0, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    growth::theta_logistic_rate(pluss::make_series({1.0}), 0.7, 10.0, 0.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

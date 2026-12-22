#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    sp::box({2}, {1.0});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

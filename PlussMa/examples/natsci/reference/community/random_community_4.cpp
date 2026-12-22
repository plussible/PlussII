#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    com::random_community(10, 1, 0.3, 0.0, 0.0, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

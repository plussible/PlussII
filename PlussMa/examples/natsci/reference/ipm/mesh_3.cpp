#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    ipm::mesh(5.0, 5.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    ipm::mesh(0.0, 5.0, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

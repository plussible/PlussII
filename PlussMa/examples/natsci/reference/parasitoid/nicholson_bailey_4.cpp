#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    par::nicholson_bailey(pluss::make_series({100.0, 10.0, 5.0}), 2.0, 0.05, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    demo::life_table(pluss::make_series({1.0, 0.8, 0.64}), pluss::make_series({0.0, 1.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

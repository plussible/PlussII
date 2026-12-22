#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto counts = pluss::make_series({10.0, 11.0, 12.0});
  try {
    pva::to_grid(pluss::make_series({0.0, 1.0, 2.5}), counts, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    pva::to_grid(pluss::make_series({0.0, 1.0, 1.0}), counts, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

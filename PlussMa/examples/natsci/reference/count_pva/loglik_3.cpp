#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto full = pluss::make_series({100.0, 104.0, 99.0, 108.0, 115.0, 111.0, 120.0, 128.0});
  const auto gaps = pluss::make_series({100.0, 104.0, nan, 108.0, 115.0, nan, 120.0, 128.0});
  out.writeln("all censuses     =", pva::loglik(full, {.mu = 0.04, .sigma2 = 0.005, .eta2 = 0.005}));
  out.writeln("two years missing =", pva::loglik(gaps, {.mu = 0.04, .sigma2 = 0.005, .eta2 = 0.005}));
  try {
    pva::loglik(pluss::make_series({100.0, 104.0, -1.0, 108.0, 115.0}), {});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

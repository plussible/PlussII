#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto counts = pluss::make_series({1.0}), pka = pluss::make_series({6.0}), sign = pluss::make_series({1.0});
  const auto ph = pluss::make_series({4.0, 5.0, 6.0, 7.0, 8.0});
  out.writeln("pH   =", ph.items<double>());
  out.writeln("beta =", ion::buffer_capacity(counts, pka, sign, ph).items<double>());
  out.writeln("peak ln(10)/4 =", std::log(10.0) / 4.0);
}

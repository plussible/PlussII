#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto pka = pluss::make_series({6.0}), sign = pluss::make_series({-1.0});
  const auto ph = pluss::make_series({5.0, 6.0, 7.0});
  const auto one = ion::buffer_capacity(pluss::make_series({1.0}), pka, sign, ph);
  const auto three = ion::buffer_capacity(pluss::make_series({3.0}), pka, sign, ph);
  out.writeln("one group    =", one.items<double>());
  out.writeln("three groups =", three.items<double>(), " ratio =", three.div(one).items<double>());
}

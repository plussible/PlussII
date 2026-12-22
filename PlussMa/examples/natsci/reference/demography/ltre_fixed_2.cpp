#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto lower = pluss::make_series({0.0, 1.5, 3.0,  0.2, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto c = demo::ltre_fixed(a, lower);
  for (int i = 0; i < 3; ++i)
    out.writeln(c.select(0, i).items<double>());
}

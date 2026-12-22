#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("complex =", lk::bound_complex(pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({0.0})).items<double>(), " closed =", (3.0 - std::sqrt(5.0)) / 2.0);
}

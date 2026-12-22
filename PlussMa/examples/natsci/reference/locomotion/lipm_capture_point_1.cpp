#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("capture point =", loc::lipm_capture_point(pluss::make_series({0.1}), pluss::make_series({0.5}), pluss::make_series({0.3})).items<double>());
}

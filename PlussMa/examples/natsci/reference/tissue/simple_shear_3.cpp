#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto gamma = pluss::make_series({0.2, 0.6, 1.0});
  for (const auto &model : {tis::neo_hookean(40.0), tis::mooney_rivlin(15.0, 5.0), tis::yeoh(20.0, -2.0, 0.3)}) {
    const auto s = tis::simple_shear(model, gamma);
    out.writeln("ratio =", s.normal_difference.div(s.shear_stress).items<double>());
  }
}

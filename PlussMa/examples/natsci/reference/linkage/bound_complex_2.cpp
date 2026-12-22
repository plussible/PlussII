#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto ligand = pluss::make_series({0.1, 0.5, 0.9, 1.0, 1.1, 2.0, 10.0});
  out.writeln("ligand  =", ligand.items<double>());
  out.writeln("complex =", lk::bound_complex(pluss::make_series({1.0}).expand({7}), ligand, pluss::make_series({6.0}).expand({7})).items<double>());
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace ionization = biology::biophysics::ionization;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // a titration curve: the net charge of one peptide from acidic to basic pH, and its isoelectric point
  const auto groups = ionization::protein_groups({"KDEHCYAGK"});
  const auto ph = pluss::series::arange(0, 7, 1, pluss::ScalarType::Float64).mul(2.0).add(1.0);
  out.writeln("pH            ", ph);
  out.writeln("net charge    ", ionization::charge(groups.counts, groups.pka, groups.sign, ph));
  out.writeln("isoelectric point = ", ionization::isoelectric_point(groups.counts, groups.pka, groups.sign));
}

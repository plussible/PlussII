#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace ionization = biology::biophysics::ionization;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // a titration curve: the net charge of one peptide from acidic to basic pH, and its isoelectric point
  const auto groups = ionization::protein_groups({"KDEHCYAGK"});
  std::vector<double> ph, charge;
  for (double p = 1.0; p <= 13.0; p += 2.0) {
    ph.push_back(p);
    charge.push_back(flat(ionization::charge(groups.counts, groups.pka, groups.sign, vec({p})))[0]);
  }
  out.writeln("pH            ", ph);
  out.writeln("net charge    ", charge);
  out.writeln("isoelectric point = ", flat(ionization::isoelectric_point(groups.counts, groups.pka, groups.sign)));
}

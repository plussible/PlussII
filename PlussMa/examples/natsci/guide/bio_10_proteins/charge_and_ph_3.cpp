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
  // a buffer works best near the pKa of its groups: histidine side chains have pKa about 6
  const auto groups = ionization::protein_groups({"HHHHHH", "DDDDDD", "KKKKKK"});
  for (double p : {3.0, 4.5, 6.0, 7.5, 9.0, 10.5, 12.0})
    out.writeln("pH ", p, ": buffer capacity (His6, Asp6, Lys6) = ", flat(ionization::buffer_capacity(groups.counts, groups.pka, groups.sign, vec({p, p, p}))));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace ionization = biology::biophysics::ionization;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the residues are the twenty one-letter codes; lower case is read as upper case, anything else is an error
  const auto upper = ionization::protein_groups({"KKRKRHK"}), lower = ionization::protein_groups({"kkrkrhk"});
  out.writeln("pI of KKRKRHK and kkrkrhk: ", flat(ionization::isoelectric_point(upper.counts, upper.pka, upper.sign)), flat(ionization::isoelectric_point(lower.counts, lower.pka, lower.sign)));
  try { (void)ionization::protein_groups({"KKXRK"}); }
  catch (const pluss::Error &e) { out.writeln("a sequence with X: ", e.message()); }
  try { (void)ionization::protein_groups({"KK RK"}); }
  catch (const pluss::Error &e) { out.writeln("a sequence with a space: ", e.message()); }
  try { (void)ionization::protein_groups({""}); }
  catch (const pluss::Error &e) { out.writeln("an empty sequence: ", e.message()); }
  // the isoelectric point lies where the net charge is zero: check it
  const auto g = ionization::protein_groups({"KKRKRHK", "DDEEDEY"});
  const auto pi = ionization::isoelectric_point(g.counts, g.pka, g.sign);
  out.writeln("net charge at the isoelectric points: ", flat(ionization::charge(g.counts, g.pka, g.sign, pi).abs()));
}

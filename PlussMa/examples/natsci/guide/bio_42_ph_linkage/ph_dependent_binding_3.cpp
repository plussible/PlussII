#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace linkage = biology::biophysics::linkage;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a ligand binds a receptor with one titratable group, pKa 7.0 in the free receptor and 8.0 in the complex, so binding takes up a proton at pH between
  const double log10_k_ref = 7.0;                                     // log10 of the association constant of the unprotonated pair
  const auto ph = vec({5.0, 6.0, 7.0, 7.5, 8.0, 9.0, 10.0});
  const auto free_ln_z = linkage::ln_partition_polyprotic(vec({7.0}), ph);          // free receptor: log10 beta_1 = pKa = 7.0
  const auto bound_ln_z = linkage::ln_partition_polyprotic(vec({8.0}), ph);         // complex: pKa = 8.0
  const auto log10_kapp = linkage::log10_apparent_constant(vec({log10_k_ref}), bound_ln_z, free_ln_z);
  out.writeln("pH                          ", flat(ph));
  out.writeln("log10 apparent constant     ", flat(log10_kapp));
  // fraction of the receptor that is complexed with 1 micromolar receptor and 1 micromolar ligand (concentrations in mol/L)
  const auto complex = linkage::bound_complex(vec({1e-6}), vec({1e-6}), log10_kapp);
  out.writeln("complex at 1 uM + 1 uM, uM  ", flat(complex.mul(1e6)));
  // observed enthalpy depends on the buffer, because the proton released or taken up goes to or from the buffer
  const auto dh_int = vec({-40.0});
  for (const auto &[name, dh_buffer] : {std::pair<const char *, double>{"phosphate", 5.1}, {"HEPES", 21.0}, {"Tris", 47.5}})
    out.writeln("observed enthalpy in ", name, ": ", flat(linkage::observed_enthalpy(dh_int, vec({0.6}), vec({dh_buffer})))[0], " kJ/mol (0.6 protons taken up)");
}

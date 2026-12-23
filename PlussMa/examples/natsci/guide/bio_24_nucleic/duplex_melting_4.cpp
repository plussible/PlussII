#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace na = biology::biophysics::nucleic_acids;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
// melting temperature in Celsius of a duplex of the given strand (no other strand in excess), 250 nM of each strand, in 50 mM Na+ (salt correction method 5)
static double melt(const std::string &sequence, double sodium_mm, double strand_nm = 250.0) {
  const auto duplex = na::duplex_thermodynamics(sequence, na::table("DNA_NN4"));
  return flat(na::melting_temperature(duplex, vec({strand_nm}), vec({strand_nm}), 5, vec({sodium_mm}), vec({0.0}), vec({0.0}), vec({0.0}), vec({0.0})))[0];
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  try { (void)na::duplex_thermodynamics("ATGXGT", na::table("DNA_NN4")); } catch (const pluss::Error &e) { out.writeln("a letter that is not a base: ", e.message()); }
  try { (void)na::duplex_thermodynamics("A", na::table("DNA_NN4")); } catch (const pluss::Error &e) { out.writeln("one base: ", e.message()); }
  try { (void)na::table("DNA_NN9"); } catch (const pluss::Error &e) { out.writeln("unknown table: ", e.message()); }
  // concentrations are in nM and salt in mM; a value in the wrong unit is not an error, it is a different experiment
  out.writeln("250 nM of each strand:              ", melt("ATGCGTACGTTAGC", 50.0, 250.0), " C");
  out.writeln("the molar value 2.5e-7 given as nM:  ", melt("ATGCGTACGTTAGC", 50.0, 2.5e-7), " C");
  out.writeln("sodium 50 mM:                       ", melt("ATGCGTACGTTAGC", 50.0), " C");
  out.writeln("sodium 0.05 (molar given as mM):     ", melt("ATGCGTACGTTAGC", 0.05), " C");
}

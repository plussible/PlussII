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
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // longer strands and strands rich in G and C (three hydrogen bonds each) melt at higher temperature
  for (const std::string seq : {"ATATATATATAT", "ATGCATGCATGC", "GCGCGCGCGCGC", "ATGCGTACGTTAGC", "ATGCGTACGTTAGCATGCGTACGT"}) {
    const auto duplex = na::duplex_thermodynamics(seq, na::table("DNA_NN4"));
    out.writeln(seq, ": length ", duplex.length, ", GC fraction ", duplex.gc_fraction, ", enthalpy ", duplex.dh_kcal, " kcal/mol, melting temperature ", melt(seq, 50.0), " C");
  }
}

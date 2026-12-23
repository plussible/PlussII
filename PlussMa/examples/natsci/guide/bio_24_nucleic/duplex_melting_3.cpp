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
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // a melting curve: the fraction of strands in the duplex as the temperature rises, for 1 uM of each strand in 50 mM sodium
  const auto duplex = na::duplex_thermodynamics("ATGCGTACGTTAGC", na::table("DNA_NN4"));
  const auto t = pluss::series::arange(0, 9, 1, pluss::ScalarType::Float64).mul(5.0).add(30.0).add(273.15);
  // the equilibrium constant refers to 1 M sodium; the salt correction (for 50 mM Na+, method 5) adds an entropy term
  const double correction = flat(na::salt_correction(vec({50.0}), vec({0.0}), vec({0.0}), vec({0.0}), vec({0.0}), 5, duplex))[0];
  const auto k = na::equilibrium_constant(duplex, t, correction);
  const auto duplex_fraction = na::duplex_fraction(k, t.mul(0.0).add(1.0e-6), t.mul(0.0).add(1.0e-6), false);
  out.writeln("temperature (C)     ", flat(t.sub(273.15)));
  out.writeln("fraction in duplex  ", flat(duplex_fraction));
}

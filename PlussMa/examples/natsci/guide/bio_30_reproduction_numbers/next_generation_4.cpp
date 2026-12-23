#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace epi = biology::epidemiology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // an F/V split that is not epidemiologically consistent is rejected: V must have non-positive off-diagonals and F must be non-negative
  epi::Split bad;
  bad.infected = 1;
  bad.infections = [](const pluss::Series &x) { return x.neg(); };   // new infections that fall as the infected grow
  bad.transfers = [](const pluss::Series &x) { return x; };
  try {
    epi::next_generation(bad, vec({0.0, 0.0}));
  } catch (const pluss::Error &e) {
    out.writeln("negative infections: ", e.message());
  }
  // asking for more infected compartments than the state has
  epi::Split wide = epi::treatment_split(epi::TreatmentParams{});
  wide.infected = 9;
  try {
    epi::next_generation(wide, vec({0.0, 0.0, 1.0, 0.0}));
  } catch (const pluss::Error &e) {
    out.writeln("too many infected compartments: ", e.message());
  }
  // the matrix is only meaningful at the disease-free state; elsewhere the sign checks may refuse it
  epi::TreatmentParams p;
  p.beta1 = 1.5; p.beta2 = 0.4; p.d = 0.05; p.nu = 0.3; p.r1 = 0.2; p.r2 = 0.35; p.q = 0.7;
  out.writeln("R0 at the disease-free state  ", flat(epi::reproduction_number(epi::treatment_split(p), vec({0.0, 0.0, 1.0, 0.0}))));
  try {
    out.writeln("R0 at a state with infection present ", flat(epi::reproduction_number(epi::treatment_split(p), vec({0.1, 0.1, 0.7, 0.1}))));
  } catch (const pluss::Error &e) {
    out.writeln("state with infection present: ", e.message());
  }
}

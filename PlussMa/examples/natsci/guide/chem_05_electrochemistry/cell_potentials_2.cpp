#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // equilibrium potentials of K+ across a membrane at body temperature: outside 5 mM, inside 140 mM
  const auto t = vec({310.0});
  out.writeln("K+  (mV)  ", flat(ec::ion_potential(vec({5.0}), vec({140.0}), 1.0, t).mul(1000.0)));
  // Na+ outside 145 mM, inside 12 mM; Cl- (valence -1) outside 110 mM, inside 10 mM; Ca2+ outside 2 mM, inside 0.0001 mM
  out.writeln("Na+ (mV)  ", flat(ec::ion_potential(vec({145.0}), vec({12.0}), 1.0, t).mul(1000.0)));
  out.writeln("Cl- (mV)  ", flat(ec::ion_potential(vec({110.0}), vec({10.0}), -1.0, t).mul(1000.0)));
  out.writeln("Ca2+ (mV) ", flat(ec::ion_potential(vec({2.0}), vec({0.0001}), 2.0, t).mul(1000.0)));
  // the ratio of concentrations decides, not their size: ten-fold ratio at four temperatures
  const auto tt = vec({273.15, 293.15, 310.0, 330.0});
  out.writeln("ten-fold K+ ratio (mV)  ", flat(ec::ion_potential(vec({1.0, 1.0, 1.0, 1.0}), vec({0.1, 0.1, 0.1, 0.1}), 1.0, tt).mul(1000.0)));
}

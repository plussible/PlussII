#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace epi = biology::epidemiology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the next-generation matrix F V^-1: entry (i, j) is the number of new cases in infected compartment i caused by one person in compartment j over its lifetime
  epi::TreatmentParams p;
  p.beta1 = 1.5; p.beta2 = 0.4; p.d = 0.05; p.nu = 0.3; p.r1 = 0.2; p.r2 = 0.35; p.q = 0.7;
  const auto dfe = vec({0.0, 0.0, 1.0, 0.0});
  const auto k = epi::next_generation(epi::treatment_split(p), dfe);
  out.writeln("next-generation matrix (E, I rows) ", k);
  // new infections appear only as exposed people (row E); the second row is zero. The dominant eigenvalue of K is R0
  const auto a = k.reshape({-1});
  const auto trace = a.select(0, 0).add(a.select(0, 3)), det = a.select(0, 0).mul(a.select(0, 3)).sub(a.select(0, 1).mul(a.select(0, 2)));
  out.writeln("dominant eigenvalue from the 2x2 formula ", trace.add(trace.square().sub(det.mul(4.0)).sqrt()).mul(0.5));
  out.writeln("reproduction_number                   ", epi::reproduction_number(epi::treatment_split(p), dfe));
}

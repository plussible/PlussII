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
  // exposed (E), infectious (I), susceptible (S) and treated (T) people. Infection at beta1 (untreated) and beta2 (treated), latency rate nu,
  // treatment of exposed people at r1 and of infectious people at r2, a fraction q of the treated infectious stay treated, and births = deaths = d
  epi::TreatmentParams p;
  p.beta1 = 1.5; p.beta2 = 0.4; p.d = 0.05; p.nu = 0.3; p.r1 = 0.2; p.r2 = 0.35; p.q = 0.7;
  const auto dfe = vec({0.0, 0.0, 1.0, 0.0});   // nobody infected, everybody susceptible
  const auto split = epi::treatment_split(p);
  out.writeln("R0 with treatment                  ", flat(epi::reproduction_number(split, dfe)));
  // the closed form: beta1 nu / ((d + nu + r1)(d + r2) - nu (1 - q) r2)
  out.writeln("closed form                        ", std::vector<double>{1.5 * 0.3 / ((0.05 + 0.3 + 0.2) * (0.05 + 0.35) - 0.3 * 0.3 * 0.35)});
  // switch the treatment off: R0 = beta1 nu / (d (d + nu))
  epi::TreatmentParams none = p;
  none.r1 = 0.0;
  none.r2 = 0.0;
  out.writeln("R0 without treatment               ", flat(epi::reproduction_number(epi::treatment_split(none), dfe)));
  out.writeln("closed form                        ", std::vector<double>{1.5 * 0.3 / (0.05 * 0.35)});
  // the DFE is an equilibrium: the rates there are zero
  out.writeln("largest rate at the disease-free state ", std::vector<double>{epi::treatment_rate(dfe, p).abs().max().item<double>()});
}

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
  // a batch of settings in one call: R0 against the infection rate beta1 and against the treatment rate r2 of infectious people
  epi::TreatmentParams p;
  p.beta1 = 1.5; p.beta2 = 0.4; p.d = 0.05; p.nu = 0.3; p.r1 = 0.2; p.r2 = 0.35; p.q = 0.7;
  const auto dfe = vec({0.0, 0.0, 1.0, 0.0});
  epi::TreatmentParams sweep = p;
  sweep.beta1 = vec({0.5, 1.0, 1.5, 2.0}).unsqueeze(-1);   // shape [4, 1] broadcasts against the [4, 4] states
  const auto lanes = dfe.unsqueeze(0).unite(std::vector<pluss::Series>{dfe.unsqueeze(0), dfe.unsqueeze(0), dfe.unsqueeze(0)}, 0);
  out.writeln("beta1                    ", std::vector<double>{0.5, 1.0, 1.5, 2.0});
  out.writeln("R0                       ", flat(epi::reproduction_number(epi::treatment_split(sweep), lanes)));
  epi::TreatmentParams rates = p;
  rates.r2 = vec({0.0, 0.2, 0.5, 1.0, 2.0}).unsqueeze(-1);
  const auto lanes5 = dfe.unsqueeze(0).unite(std::vector<pluss::Series>{dfe.unsqueeze(0), dfe.unsqueeze(0), dfe.unsqueeze(0), dfe.unsqueeze(0)}, 0);
  out.writeln("treatment rate r2        ", std::vector<double>{0.0, 0.2, 0.5, 1.0, 2.0});
  out.writeln("R0                       ", flat(epi::reproduction_number(epi::treatment_split(rates), lanes5)));
}

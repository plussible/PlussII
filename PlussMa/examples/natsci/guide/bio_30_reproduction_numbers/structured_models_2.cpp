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
  // two strains: the first has beta1 = 0.9 and clears at gamma1 = 0.3, the second beta2 = 1.4 and gamma2 = 0.5; deaths b = 0.2. R0 of a strain = beta / (b + gamma)
  epi::MultistrainParams p;
  p.beta1 = 0.9; p.beta2 = 1.4; p.b = 0.2; p.gamma1 = 0.3; p.gamma2 = 0.5; p.nu = 0.0;
  const auto dfe = vec({0.0, 0.0, 1.0});
  out.writeln("R0 of the two strains by hand ", std::vector<double>{0.9 / 0.5, 1.4 / 0.7});
  out.writeln("R0 of the model               ", flat(epi::reproduction_number(epi::multistrain_split(p), dfe)));
  // both strains introduced at a tiny level: the one with the higher R0 takes over
  const auto rate = [&](const pluss::Series &x) { return epi::multistrain_rate(x, p); };
  for (double t : {50.0, 200.0, 1000.0})
    out.writeln("t = ", std::vector<double>{t}, "  (I1, I2, S) ", flat(dynamics::simulate(rate, vec({0.001, 0.001, 0.998}), 0.0, t, 20000)));
}

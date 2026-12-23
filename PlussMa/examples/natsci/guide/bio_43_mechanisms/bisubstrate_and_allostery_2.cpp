#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace enzymes = natsci::biology::systems::enzymes;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
static enzymes::Step step(int from, int to, double k, int species = -1, double sign = 0.0) { enzymes::Step s; s.from = from; s.to = to; s.k = k; s.species = species; s.product_sign = sign; return s; }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a mechanism is a list of steps between enzyme states. States: 0 free enzyme E, 1 complex ES. Steps: E + S -> ES (k1 = 10 per uM per s, species 0 = the substrate),
  // ES -> E + S (k-1 = 1), ES -> E + P (kcat = 0.5, releases product)
  const enzymes::Mechanism mm{2, {step(0, 1, 10.0, 0), step(1, 0, 1.0), step(1, 0, 0.5, -1, 1.0)}};
  const auto s = vec({0.02, 0.05, 0.15, 0.5, 2.0, 10.0}).unsqueeze(-1);            // substrate concentrations, one lane each
  const auto pi = enzymes::steady_state(mm, s);
  out.writeln("substrate               ", flat(s));
  out.writeln("fraction of enzyme as ES ", flat(pi.select(-1, 1)));
  out.writeln("turnover per enzyme     ", flat(enzymes::turnover(mm, s)));
  const double km = (1.0 + 0.5) / 10.0;
  std::vector<double> formula; for (double c : flat(s)) formula.push_back(0.5 * c / (km + c));
  out.writeln("kcat S / (Km + S)       ", formula, "   with Km = (k-1 + kcat) / k1 = ", km);
}

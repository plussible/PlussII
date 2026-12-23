#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace linkage = biology::biophysics::linkage;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // phosphate: cumulative protonation constants log10 beta_k = sum of the first k protonation constants of PO4^3-: 12.35, 19.55, 21.70
  const auto log10_beta = vec({12.35, 19.55, 21.70});
  const auto ph = vec({1.0, 2.15, 4.5, 7.2, 9.0, 12.35});
  const auto f = linkage::polyprotic_fractions(log10_beta, ph);       // [pH, species]: PO4, HPO4, H2PO4, H3PO4
  out.writeln("pH                         ", flat(ph));
  const char *names[] = {"PO4^3-", "HPO4^2-", "H2PO4^-", "H3PO4"};
  for (int s = 0; s < 4; ++s) out.writeln(names[s], std::string(26 - std::string(names[s]).size(), ' '), flat(f.select(-1, s)));
  out.writeln("mean protons bound         ", flat(linkage::mean_protons_polyprotic(log10_beta, ph)));
  out.writeln("sum of fractions           ", flat(f.sum(-1, false)));
}

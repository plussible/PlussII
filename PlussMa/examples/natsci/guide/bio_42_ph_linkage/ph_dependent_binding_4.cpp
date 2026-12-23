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
  // phosphate again, but with the stepwise pKa values 12.35, 7.20 and 2.15 entered where cumulative log10 beta values are expected
  const auto ph = vec({2.15, 7.2, 12.35});
  const auto right = linkage::polyprotic_fractions(vec({12.35, 19.55, 21.70}), ph);
  const auto wrong = linkage::polyprotic_fractions(vec({12.35, 7.20, 2.15}), ph);
  out.writeln("cumulative constants (12.35, 19.55, 21.70): mean protons ", flat(linkage::mean_protons_polyprotic(vec({12.35, 19.55, 21.70}), ph)));
  out.writeln("stepwise values entered by mistake        : mean protons ", flat(linkage::mean_protons_polyprotic(vec({12.35, 7.20, 2.15}), ph)));
  out.writeln("fractions at pH 7.2, right: ", flat(right.select(0, 1)));
  out.writeln("fractions at pH 7.2, wrong: ", flat(wrong.select(0, 1)));
}

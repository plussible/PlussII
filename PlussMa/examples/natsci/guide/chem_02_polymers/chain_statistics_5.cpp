#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace polymers = chemistry::polymers;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a sample weighed rather than counted: 9 g of chains of length 100 and 1 g of chains of length 1000. molecular_weights wants the NUMBER of chains of each length, which is mass / length (times a constant)
  const auto length = vec({100.0, 1000.0});
  const auto masses = vec({9.0, 1.0});
  const auto counts = masses.div(length);
  const auto right = polymers::molecular_weights(length, counts, 0.104);
  const auto wrong = polymers::molecular_weights(length, masses, 0.104);
  out.writeln("counts = mass / length : Mn ", flat(right.mn), ", Mw ", flat(right.mw), ", dispersity ", flat(right.dispersity));
  out.writeln("masses passed as counts: Mn ", flat(wrong.mn), ", Mw ", flat(wrong.mw), ", dispersity ", flat(wrong.dispersity));
}

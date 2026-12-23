#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace enzymes = biology::systems::enzymes;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the Michaelis constant is (k-1 + kcat)/k1, not the dissociation constant k-1/k1
  const double k1 = 10.0, k_minus = 5.0, kcat = 5.0, e0 = 0.05, s0 = 2.0;
  const auto times = vec({0.5, 2.0, 6.0});
  out.writeln("km = (k-1 + kcat)/k1 = ", (k_minus + kcat) / k1, ": ", flat(enzymes::integrated_michaelis_menten(times, s0, kcat * e0, (k_minus + kcat) / k1)));
  out.writeln("km = k-1/k1 (wrong)  = ", k_minus / k1, ": ", flat(enzymes::integrated_michaelis_menten(times, s0, kcat * e0, k_minus / k1)));
}

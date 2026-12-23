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
  // a protein with independent titratable groups: counts and pKa of each class (Asp/Glu 4.0, His 6.5, Lys 10.5)
  const auto counts = vec({12.0, 4.0, 8.0});
  const auto pka = vec({4.0, 6.5, 10.5});
  const auto ph = vec({3.0, 5.0, 6.5, 7.4, 9.0, 11.0});
  out.writeln("pH                  ", flat(ph));
  out.writeln("protons bound       ", flat(linkage::mean_protons_independent(counts, pka, ph)));
  out.writeln("ln partition fn.    ", flat(linkage::ln_partition_independent(counts, pka, ph)));
  // the slope of ln Z against pH is minus the number of bound protons (Wyman linkage): check it by a central difference
  const auto up = flat(linkage::ln_partition_independent(counts, pka, ph.add(1e-5))), down = flat(linkage::ln_partition_independent(counts, pka, ph.sub(1e-5)));
  std::vector<double> slope;
  for (std::size_t i = 0; i < up.size(); ++i) slope.push_back(-(up[i] - down[i]) / 2e-5 / std::log(10.0));
  out.writeln("-d log10 Z / d pH   ", slope);
}

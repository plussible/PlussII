#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace genetics = biology::genetics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // allele A starts at 1% and is favoured: AA 1.2, Aa 1.1, aa 1.0 (additive, s = 0.1)
  const auto w = genetics::additive(0.1);
  auto p = vec({0.01, 0.01, 0.01}).mul(vec({1.0, 5.0, 20.0}));  // three starting frequencies, 1%, 5%, 20%
  out.writeln("generation 0   ", flat(p));
  for (int g = 1; g <= 100; ++g) {
    p = genetics::expected_next(p, w);
    if (g == 25 || g == 50 || g == 100) out.writeln("generation ", g, "   ", flat(p));
  }
  out.writeln("mean fitness at 50% A = ", flat(genetics::mean_fitness(vec({0.5}), w)));
  out.writeln("genotype shares at 30% A (AA, Aa, aa) = ", flat(genetics::hardy_weinberg(vec({0.3}))));

  // heterozygote advantage: AA 0.9, Aa 1.0, aa 0.7 keeps both alleles
  out.writeln("polymorphic equilibrium frequency of A = ", flat(genetics::heterozygote_advantage_equilibrium(vec({0.1}), vec({0.3}))));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace genetics = biology::genetics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // heterozygote_advantage_equilibrium(s, t) is for fitnesses 1 - s, 1, 1 - t: the order of the two arguments matters
  out.writeln("AA 0.9, Aa 1.0, aa 0.7 (s = 0.1, t = 0.3): ", flat(genetics::heterozygote_advantage_equilibrium(vec({0.1}), vec({0.3}))));
  out.writeln("arguments swapped:                          ", flat(genetics::heterozygote_advantage_equilibrium(vec({0.3}), vec({0.1}))));
  // the frequency is for allele A: starting a favoured allele at 99% instead of 1% reverses the story
  auto p = vec({0.01, 0.99});
  for (int g = 0; g < 20; ++g) p = genetics::expected_next(p, genetics::additive(0.1));
  out.writeln("after 20 generations from 1% and 99%: ", flat(p));
}

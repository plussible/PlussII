#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace genetics = biology::genetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the same advantage for allele A, expressed in three ways (genotype fitnesses AA, Aa, aa)
  genetics::Fitness additive = genetics::additive(0.1);          // 1.2, 1.1, 1.0
  genetics::Fitness dominant;  dominant.aa = 1.1;  dominant.ab = 1.1;  dominant.bb = 1.0;
  genetics::Fitness recessive; recessive.aa = 1.1; recessive.ab = 1.0;  recessive.bb = 1.0;
  const auto run = [&](const char *label, const genetics::Fitness &w) {
    auto p = vec({0.1});
    std::vector<pluss::Series> at;   // the frequency at the generations asked for
    for (int g = 1; g <= 150; ++g) {
      p = genetics::expected_next(p, w);
      if (g == 25 || g == 50 || g == 100 || g == 150) at.push_back(p.reshape({-1}).slice(0, 0, 1, 1));
    }
    out.writeln(label, at.front().unite(std::vector<pluss::Series>(at.begin() + 1, at.end()), 0));
  };
  out.writeln("frequency of A at generations 25, 50, 100, 150, starting from 0.1");
  run("additive          ", additive);
  run("A dominant        ", dominant);
  run("A recessive       ", recessive);
}

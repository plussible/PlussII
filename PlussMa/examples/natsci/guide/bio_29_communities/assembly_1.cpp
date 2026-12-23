#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three resident species and one outsider; A_ij is the effect of species j on the growth of species i
  const auto r = vec({1.0, 0.8, 0.6, 0.5});
  const auto a = pluss::series::make({{-1.0, -0.4, -0.2, -0.3}, {-0.3, -1.0, -0.3, -0.2}, {-0.2, -0.5, -1.0, -0.4}, {-0.6, -0.6, -0.5, -1.0}}).to(pluss::ScalarType::Float64);
  // equilibrium of the community that consists of species 1 and 2 only: the entries of absent species stay zero
  const auto both = vec({1.0, 1.0, 0.0, 0.0});
  out.writeln("equilibrium of {1,2}          ", flat(community::resident_equilibrium(r, a, both)));
  out.writeln("growth rates of all four there ", flat(community::invasion_growth_rate(r, a, both)));
  // the same for {1} alone and for {1,2,3}
  out.writeln("equilibrium of {1}            ", flat(community::resident_equilibrium(r, a, vec({1.0, 0.0, 0.0, 0.0}))));
  out.writeln("equilibrium of {1,2,3}        ", flat(community::resident_equilibrium(r, a, vec({1.0, 1.0, 1.0, 0.0}))));
  out.writeln("growth rate of species 4 in {1,2,3} ", std::vector<double>{flat(community::invasion_growth_rate(r, a, vec({1.0, 1.0, 1.0, 0.0})))[3]});
}

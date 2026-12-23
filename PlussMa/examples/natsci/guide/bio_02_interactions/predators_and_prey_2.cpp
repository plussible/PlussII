#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace inter = population::interaction;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // how many prey one predator eats per unit time at prey densities from 0.5 to 40: the three Holling responses
  const auto prey = vec({0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 40.0});
  out.writeln("prey density        ", flat(prey));
  out.writeln("Holling I   (a = 0.5)            ", flat(inter::holling1(prey, 0.5)));
  out.writeln("Holling II  (a = 0.5, h = 1)     ", flat(inter::holling2(prey, 0.5, 1.0)));
  out.writeln("Holling III (a = 0.1, h = 1, n=2)", flat(inter::holling3(prey, 0.1, 1.0)));
}

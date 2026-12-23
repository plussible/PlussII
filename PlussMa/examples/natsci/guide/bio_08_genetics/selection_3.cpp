#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace genetics = biology::genetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // a recessive harmful allele a is removed by selection (aa has fitness 0.5) and made again by mutation A -> a at rate 1e-3
  genetics::Fitness w; w.aa = 1.0; w.ab = 1.0; w.bb = 0.5;
  auto p = vec({1.0});      // start with only the normal allele
  for (int g = 1; g <= 600; ++g) {
    p = genetics::expected_next(p, w, 1.0e-3, 0.0);
    if (g == 10 || g == 50 || g == 200 || g == 600) out.writeln("generation ", g, ": frequency of the harmful allele = ", 1.0 - flat(p)[0]);
  }
  out.writeln("balance predicted by sqrt(mu / s) = ", std::sqrt(1.0e-3 / 0.5));
}

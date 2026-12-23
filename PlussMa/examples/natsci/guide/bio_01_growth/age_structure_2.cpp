#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace age = biology::population::age_structured;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const age::Grid grid{.step = 0.5, .nodes = 41};   // ages 0 to 20
  const auto ages = grid.ages();
  // senescent mortality that rises with age, mu(a) = 0.05 + 0.002 a^2, and the survivorship it gives
  const auto mu = ages.square().mul(0.002).add(0.05);
  const auto survival = age::survivorship(mu, grid);
  for (double a : {0.0, 2.0, 5.0, 10.0, 15.0, 20.0}) out.writeln("age ", a, ": survivorship = ", flat(survival.select(-1, static_cast<std::int64_t>(a / 0.5)))[0]);
  // life expectancy is the area under the survivorship curve
  out.writeln("expected years lived up to age 20 = ", flat(survival.antidiff().trapezoid(0.5, -1))[0]);
}

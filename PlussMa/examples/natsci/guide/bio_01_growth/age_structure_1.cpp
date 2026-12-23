#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace age = biology::population::age_structured;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  // constant death rate 0.5; births only between ages 2 and 10, at rate 1.2
  const auto mu = ages.mul(0.0).add(0.5);
  const auto beta = ages.ge(2.0).logical_and(ages.le(10.0)).to(pluss::ScalarType::Float64).mul(2.5);
  const auto table = age::euler_lotka(mu, beta, grid);
  out.writeln("net reproductive rate R0 = ", flat(table.r0));
  out.writeln("intrinsic rate r         = ", flat(table.r));
  // simulate from an arbitrary age distribution and watch the total settle onto exp(r t)
  const age::Model model{.mortality = [&](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); },
                         .fecundity = [&](const pluss::Series &a, const pluss::Series &) {
                           return a.ge(2.0).logical_and(a.le(10.0)).to(pluss::ScalarType::Float64).mul(2.5);
                         }};
  auto n = ages.mul(-0.5).exp();
  double previous = flat(age::total(n, grid))[0];
  for (int year = 1; year <= 20; ++year) {
    n = age::simulate(n, model, grid, 10);
    const double now = flat(age::total(n, grid))[0];
    if (year % 5 == 0) out.writeln("year ", year, ": growth rate over the last year = ", std::log(now / previous));
    previous = now;
  }
}

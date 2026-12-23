#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace age = biology::population::age_structured;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mu = ages.mul(0.0).add(0.5);
  // fecundity 0.4 instead of 2.5 between ages 2 and 10: a lifetime does not replace the parent
  for (double b : {2.5, 0.4}) {
    const auto beta = ages.ge(2.0).logical_and(ages.le(10.0)).to(pluss::ScalarType::Float64).mul(b);
    const auto table = age::euler_lotka(mu, beta, grid);
    out.writeln("fecundity ", b, ": R0 = ", flat(table.r0), ", r = ", flat(table.r));
  }
  // a grid that ends before breeding starts cannot see any births at all
  const age::Grid short_grid{.step = 0.1, .nodes = 15};
  const auto short_ages = short_grid.ages();
  const auto short_beta = short_ages.ge(2.0).to(pluss::ScalarType::Float64).mul(2.5);
  out.writeln("grid ending at age 1.4: R0 = ", flat(age::euler_lotka(short_ages.mul(0.0).add(0.5), short_beta, short_grid).r0));
}

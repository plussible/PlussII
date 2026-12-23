#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace age = biology::population::age_structured;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const age::Grid grid{.step = 0.1, .nodes = 150};
  const auto ages = grid.ages();
  // density dependence: births fall as the total population N grows, beta(a, N) = 3 (a >= 1) / (1 + N / 5)
  const age::Model model{
      .mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.4); },
      .fecundity = [](const pluss::Series &a, const pluss::Series &total) {
        const auto adult = a.ge(1.0).to(pluss::ScalarType::Float64);
        return adult.mul(3.0).div(total.unsqueeze(-1).div(5.0).add(1.0));
      },
      .density_dependent = true};
  auto n = ages.mul(-0.5).exp();
  for (int year = 0; year <= 40; year += 10) {
    out.writeln("year ", year, ": total population = ", flat(age::total(n, grid))[0]);
    n = age::simulate(n, model, grid, 100);
  }
}

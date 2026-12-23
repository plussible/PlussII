#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace structured = population::structured;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // an age-structured (Leslie) matrix from fertilities and survival: age classes 0, 1, 2, 3
  const auto fertility = vec({0.0, 1.2, 2.5, 1.0});
  const auto survival = vec({0.6, 0.7, 0.4});
  const auto leslie = structured::leslie(fertility, survival);
  out.writeln("Leslie matrix rows (flattened) = ", flat(leslie));
  const auto e = structured::dominant(leslie);
  out.writeln("long-run growth rate lambda    = ", flat(e.lambda));
  // project 100 individuals, all newborn, forward and watch the yearly growth ratio approach lambda
  auto n = vec({100.0, 0.0, 0.0, 0.0});
  double previous = 100.0;
  for (int year = 1; year <= 12; ++year) {
    n = structured::project(leslie, n, 1);
    const double total = flat(n.sum())[0];
    if (year == 1 || year == 4 || year == 8 || year == 12) out.writeln("year ", year, ": total = ", total, ", growth over the year = ", total / previous);
    previous = total;
  }
}

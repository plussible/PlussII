#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }

namespace inter = population::interaction;
namespace community = population::community;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // as competition between species 1 and 2 grows stronger, the interior equilibrium of the three-species community changes; find where it stops being feasible
  const auto r = vec({1.0, 0.8, 0.6});
  std::vector<double> strengths = {0.2, 0.5, 0.8, 1.0, 1.2};
  for (double c : strengths) {
    const auto a = mat({{-1.0, -c, -0.2}, {-c, -1.0, -0.3}, {-0.2, -0.5, -1.0}});
    const auto n = inter::glv_equilibrium(r, a);
    out.writeln("competition ", c, ": equilibrium = ", n, ", feasible = ", (inter::is_feasible(n).to(pluss::ScalarType::Float64)).reshape({-1}).select(0, 0).item<double>() > 0.5 ? "yes" : "no");
  }
}

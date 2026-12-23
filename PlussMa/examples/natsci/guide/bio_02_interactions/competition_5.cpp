#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace inter = biology::population::interaction;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the interaction matrix holds signed effects: competition is NEGATIVE. Entering the strengths as positive numbers is a different community
  const auto r = vec({1.0, 0.8, 0.6});
  const auto right = mat({{-1.0, -0.4, -0.2}, {-0.3, -1.0, -0.3}, {-0.2, -0.5, -1.0}});
  const auto wrong = mat({{1.0, 0.4, 0.2}, {0.3, 1.0, 0.3}, {0.2, 0.5, 1.0}});
  for (const auto &a : {right, wrong}) {
    const auto n = inter::glv_equilibrium(r, a);
    out.writeln("equilibrium ", flat(n), ", feasible ", flat(inter::is_feasible(n).to(pluss::ScalarType::Float64)), ", spectral abscissa ", flat(community::spectral_abscissa(inter::glv_jacobian_at(n, a))));
  }
}

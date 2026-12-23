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
  // three species with growth rates r and interaction matrix A: dn_i = n_i (r_i + sum_j A_ij n_j)
  const auto r = vec({1.0, 0.8, 0.6});
  const auto a = mat({{-1.0, -0.4, -0.2}, {-0.3, -1.0, -0.3}, {-0.2, -0.5, -1.0}});
  const auto n_star = inter::glv_equilibrium(r, a);
  out.writeln("interior equilibrium       = ", flat(n_star));
  out.writeln("all positive (1 = yes)    = ", flat(inter::is_feasible(n_star).to(pluss::ScalarType::Float64)));
  out.writeln("rate at the equilibrium    = ", flat(inter::glv_rate(n_star, r, a)));
  const auto jac = inter::glv_jacobian_at(n_star, a);
  out.writeln("spectral abscissa of J     = ", flat(community::spectral_abscissa(jac)));

  // a second community whose strong competition makes the interior equilibrium infeasible
  const auto harsh = mat({{-1.0, -0.4, -0.2}, {-0.3, -1.0, -0.3}, {-1.5, -1.5, -1.0}});
  const auto n_harsh = inter::glv_equilibrium(r, harsh);
  out.writeln("harsh equilibrium          = ", flat(n_harsh));
  out.writeln("all positive (1 = yes)    = ", flat(inter::is_feasible(n_harsh).to(pluss::ScalarType::Float64)));

  // can species 3 invade when only species 1 and 2 are resident?
  const auto resident = vec({1.0, 1.0, 0.0});
  out.writeln("invasion growth rates      = ", flat(community::invasion_growth_rate(r, a, resident)));
}

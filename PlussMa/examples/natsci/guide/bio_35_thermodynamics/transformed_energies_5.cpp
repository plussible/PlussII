#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace thermo = biology::metabolism::thermodynamics;
namespace pathway = biology::metabolism::pathway_thermodynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double t = 298.15;
  const auto ph = vec({6.0, 7.0, 8.0});
  const auto ionic = vec({0.1});
  // one metabolite as a group of two microspecies: the neutral major form and a deprotonated form (charge -1, one proton fewer) lying 5.0 RT higher
  std::vector<thermo::Microspecies> group;
  group.push_back({0.0, 1.0, 0.0, 0.0});
  group.push_back({-1.0, 0.0, 0.0, 5.0});
  const auto both = thermo::transformed_group_gibbs(group, ph, 3.0, ionic, t);
  out.writeln("pH                                            ", flat(ph));
  out.writeln("group energy relative to the major form, kJ/mol ", flat(both.div(1000.0)));
  // the major microspecies alone
  const auto major = thermo::transformed_group_gibbs({group[0]}, ph, 3.0, ionic, t);
  out.writeln("major microspecies alone, kJ/mol               ", flat(major.div(1000.0)));
  // the contribution of the Legendre transform of the second microspecies at the three pH
  out.writeln("Legendre term of the charged species, kJ/mol   ", flat(thermo::microspecies_legendre_transform(-1.0, 0.0, 0.0, ph, 3.0, ionic, t).div(1000.0)));
}

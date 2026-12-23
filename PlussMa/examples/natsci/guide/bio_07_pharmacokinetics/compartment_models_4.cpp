#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace pk = biology::pharmacokinetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const auto k = pk::rate_matrix(mat({{0.0, 0.4}, {0.2, 0.0}}), vec({0.3, 0.0}));
  const auto dose = vec({100.0, 0.0});
  // the lowest amount reached under a repeated dose depends on the dosing interval
  for (double tau : {6.0, 12.0, 24.0}) out.writeln("dose every ", tau, " h: trough (blood, tissue) = ", flat(pk::steady_state_trough(k, dose, tau)));
  // one dose: the total exposure and where it ends up
  out.writeln("total exposure of one dose (blood, tissue) = ", flat(pk::auc_infinity(k, dose)));
}

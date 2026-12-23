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
  // blood (0) and tissue (1) as before; a drip delivers 10 units per hour into the blood
  const auto k = pk::rate_matrix(mat({{0.0, 0.4}, {0.2, 0.0}}), vec({0.3, 0.0}));
  const auto times = vec({0.0, 2.0, 6.0, 12.0, 24.0, 72.0});
  const auto drip = pk::infusion_response(k, vec({0.0, 0.0}), vec({10.0, 0.0}), times);
  out.writeln("hours   ", flat(times));
  out.writeln("blood   ", flat(drip.select(-1, 0)));
  out.writeln("tissue  ", flat(drip.select(-1, 1)));
  // the plateau of a constant infusion solves K x + u = 0
  out.writeln("long-run amounts (blood, tissue) = ", flat(dynamics::solve(k.neg(), vec({10.0, 0.0}))));
}

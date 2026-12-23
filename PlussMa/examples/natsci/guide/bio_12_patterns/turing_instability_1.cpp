#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace turing = biology::spatial::turing;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // Brusselator with a = 1: an activator diffusing at 0.05 and an inhibitor at 1.0
  const auto like = vec({0.0});
  const auto da = vec({0.05}), db = vec({1.0});
  for (double b : {1.2, 1.8, 3.0}) {
    const turing::Brusselator model{.a = 1.0, .b = b};
    const auto jacobian = model.jacobian(like);
    const auto c = turing::turing_conditions(jacobian, da, db);
    out.writeln("b = ", b, ": stable without diffusion = ", flat(c.stable_without_diffusion.to(pluss::ScalarType::Float64)),
                ", pattern forms = ", flat(c.turing_unstable.to(pluss::ScalarType::Float64)));
    if (flat(c.turing_unstable)[0] > 0.0) {
      out.writeln("    unstable band in k^2: ", flat(c.k2_lower), " to ", flat(c.k2_upper), ", centre of the band k^2 = ", flat(c.k2_critical));
      const auto k2 = vec({0.0, 0.5, 2.0, 4.0, 8.0});
      out.writeln("    growth rate at k^2 = 0, 0.5, 2, 4, 8: ", flat(turing::growth_rate(jacobian, da, db, k2)));
    }
  }
}

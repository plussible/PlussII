#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace epi = biology::epidemiology;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // SIS: recovery returns people to the susceptible state, so the infection can stay: the endemic level is 1 - gamma/beta
  const double gamma = 0.2;
  for (double beta : {0.15, 0.4, 0.8}) {
    const auto rate = [&](const pluss::Series &x) { return epi::sis_rate(x, beta, gamma); };
    const auto end = flat(dynamics::simulate(rate, vec({0.95, 0.05}), 0.0, 400.0, 8000));
    out.writeln("beta = ", beta, ": infected fraction after 400 days = ", end[1], ", predicted ", beta > gamma ? 1.0 - gamma / beta : 0.0);
  }
}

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
  // the final-size formula requires an epidemic that can take off, and positive sizes
  try {
    (void)epi::final_susceptible(vec({0.0}), vec({0.99}), vec({0.01}));
  } catch (const pluss::Error &e) {
    out.writeln("zero contact number: ", e.message());
  }
  try {
    (void)epi::sir_rate(vec({0.9, 0.1}), 0.5, 0.2);
  } catch (const pluss::Error &e) {
    out.writeln("two compartments given to the three-compartment model: ", e.message());
  }
}

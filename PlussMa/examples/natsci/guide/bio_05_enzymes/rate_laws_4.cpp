#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace kinetics = biology::systems::kinetics;
int main() {
  OutputEngine out;
  try {
    (void)kinetics::michaelis_menten(vec({1.0, 2.0}), 10.0, 0.0);
  } catch (const pluss::Error &e) {
    out.writeln("zero Km:        ", e.message());
  }
  try {
    (void)kinetics::competitive_inhibition(vec({1.0}), vec({1.0}), 10.0, 1.0, -2.0);
  } catch (const pluss::Error &e) {
    out.writeln("negative Ki:    ", e.message());
  }
  try {
    (void)kinetics::hill_activation(vec({1.0}), 10.0, 1.0, 0.0);
  } catch (const pluss::Error &e) {
    out.writeln("Hill n of zero: ", e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace estimation = common::estimation;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// initial rates of an enzyme measured at six substrate concentrations (mM -> umol/min)
static pluss::Series substrate() { return vec({0.5, 1.0, 2.0, 4.0, 8.0, 16.0}); }
static pluss::Series rate() { return vec({0.3201, 0.4880, 0.8052, 1.1356, 1.4274, 1.6291}); }
// the model sees a batch of parameter vectors beta [lanes, 2] = (Vmax, Km) and returns the predicted rates [lanes, 6]
static pluss::Series michaelis_menten(const pluss::Series &beta) {
  const auto vmax = beta.select(-1, 0).unsqueeze(-1), km = beta.select(-1, 1).unsqueeze(-1);
  return vmax.mul(substrate()).div(km.add(substrate()));
}


int main() {
  OutputEngine out;
  try {
    (void)estimation::profile_likelihood(michaelis_menten, rate(), vec({1.9, 2.7}), 2, vec({2.0, 3.0}));
  } catch (const pluss::Error &e) {
    out.writeln("index 2 of 2 parameters: ", e.message());
  }
  try {
    (void)estimation::profile_likelihood(michaelis_menten, rate(), vec({1.9, 2.7}), 1, mat({{2.0, 3.0}}));
  } catch (const pluss::Error &e) {
    out.writeln("grid as a matrix:        ", e.message());
  }
  try {
    (void)estimation::chi2_quantile(0.95, 0);
  } catch (const pluss::Error &e) {
    out.writeln("zero degrees of freedom: ", e.message());
  }
}

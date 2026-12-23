#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace stability = common::stability;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  // a stoichiometry matrix is not a Jacobian, and a NaN in the Jacobian must not read as "stable"
  try {
    (void)stability::characteristic_polynomial(mat({{1.0, -1.0, 0.0}, {0.0, 1.0, -1.0}}));
  } catch (const pluss::Error &e) {
    out.writeln("rectangular matrix: ", e.message());
  }
  try {
    (void)stability::unstable_modes(mat({{std::nan(""), 1.0}, {0.0, -1.0}}));
  } catch (const pluss::Error &e) {
    out.writeln("NaN entry:          ", e.message());
  }
  try {
    (void)stability::routh(vec({0.0, 1.0, 2.0}));
  } catch (const pluss::Error &e) {
    out.writeln("zero leading term:  ", e.message());
  }
}

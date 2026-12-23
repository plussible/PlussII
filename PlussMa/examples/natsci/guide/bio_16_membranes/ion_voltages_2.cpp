#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace membrane = biology::biophysics::membrane;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // the resting voltage of a cell that leaks several ions, weighted by their permeability (Goldman-Hodgkin-Katz): K+, Na+, Cl-
  const auto outside = vec({4.0, 145.0, 110.0}), inside = vec({140.0, 12.0, 10.0});
  const auto sign = vec({1.0, 1.0, -1.0});
  for (double p_na : {0.01, 0.05, 0.5, 5.0}) {
    const auto perm = vec({1.0, p_na, 0.45});
    out.writeln("Na permeability ", p_na, " relative to K: resting voltage = ", flat(membrane::ghk_voltage(perm, outside, inside, sign, 26.7))[0], " mV");
  }
}

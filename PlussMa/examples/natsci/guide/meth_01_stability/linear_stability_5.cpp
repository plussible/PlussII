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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // an eigenvalue pair ON the imaginary axis is not "unstable", and not asymptotically stable either
  const auto centre = stability::unstable_modes(mat({{0.0, -1.0}, {1.0, 0.0}}));
  const auto damped = stability::unstable_modes(mat({{-0.1, -1.0}, {1.0, -0.1}}));
  out.writeln("centre:       unstable = ", flat(centre.unstable), "  marginal = ", flat(centre.marginal));
  out.writeln("damped spiral: unstable = ", flat(damped.unstable), "  marginal = ", flat(damped.marginal));
  const bool centre_attracts = flat(centre.unstable)[0] == 0.0 && flat(centre.marginal)[0] == 0.0;
  out.writeln("unstable == 0 alone says the centre attracts: ", centre_attracts ? "yes" : "no", " (marginal has to be 0 as well)");
}

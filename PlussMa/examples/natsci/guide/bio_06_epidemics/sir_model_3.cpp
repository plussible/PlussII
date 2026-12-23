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
  // contact numbers from just above 1 to 5 in one call: closed-form final size and peak
  const auto sigma = vec({1.2, 1.5, 2.0, 3.0, 5.0});
  const auto s0 = vec({0.99, 0.99, 0.99, 0.99, 0.99}), i0 = vec({0.01, 0.01, 0.01, 0.01, 0.01});
  out.writeln("contact number          ", flat(sigma));
  out.writeln("susceptible at the end  ", flat(epi::final_susceptible(sigma, s0, i0)));
  out.writeln("fraction ever infected  ", flat(s0.add(i0).sub(epi::final_susceptible(sigma, s0, i0))));
  out.writeln("peak infective fraction ", flat(epi::peak_infective(sigma, s0, i0)));
}

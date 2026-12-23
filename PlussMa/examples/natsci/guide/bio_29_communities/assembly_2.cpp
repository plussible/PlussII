#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // build the community by invasion: species arrive one at a time, and join if their growth rate when rare in the current residents is positive
  const auto r = vec({1.0, 0.8, 0.6, 0.5});
  const auto a = pluss::series::make({{-1.0, -0.4, -0.2, -0.3}, {-0.3, -1.0, -0.3, -0.2}, {-0.2, -0.5, -1.0, -0.4}, {-0.6, -0.6, -0.5, -1.0}}).to(pluss::ScalarType::Float64);
  std::vector<double> mask{0.0, 0.0, 0.0, 0.0};
  for (int s : {0, 1, 2, 3}) {
    const double growth = flat(community::invasion_growth_rate(r, a, vec(mask)))[s];
    out.writeln("species ", std::vector<double>{static_cast<double>(s + 1)}, " arrives, growth rate when rare ", std::vector<double>{growth}, growth > 0.0 ? "  joins" : "  fails");
    if (growth > 0.0) mask[s] = 1.0;
    out.writeln("   residents ", mask, " equilibrium ", flat(community::resident_equilibrium(r, a, vec(mask))));
  }
}

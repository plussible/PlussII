#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // build the community by invasion: species arrive one at a time, and join if their growth rate when rare in the current residents is positive
  const auto r = vec({1.0, 0.8, 0.6, 0.5});
  const auto a = pluss::series::make({{-1.0, -0.4, -0.2, -0.3}, {-0.3, -1.0, -0.3, -0.2}, {-0.2, -0.5, -1.0, -0.4}, {-0.6, -0.6, -0.5, -1.0}}).to(pluss::ScalarType::Float64);
  auto mask = vec({0.0, 0.0, 0.0, 0.0});
  for (int s : {0, 1, 2, 3}) {
    const auto growth = community::invasion_growth_rate(r, a, mask).reshape({-1}).select(0, s);
    const bool joins = growth.gt(0.0).item<bool>();   // each arrival depends on the residents so far, so this is a loop
    out.writeln("species ", s + 1, " arrives, growth rate when rare ", growth, joins ? "  joins" : "  fails");
    if (joins) mask = mask.add(pluss::series::arange(0, 4, 1, pluss::ScalarType::Float64).eq(static_cast<double>(s)).to(pluss::ScalarType::Float64));
    out.writeln("   residents ", mask, " equilibrium ", community::resident_equilibrium(r, a, mask));
  }
}

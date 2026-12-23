#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace step_growth = chemistry::step_growth;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a network polymer from a three-armed monomer (functionality 3) and a two-armed one (functionality 2), mixed in equal amounts
  const double f = 3.0, g = 2.0;
  const auto ratio = vec({1.0});
  out.writeln("conversion at the gel point (equal amounts)  = ", flat(step_growth::critical_conversion(f, g, ratio)));
  out.writeln("conversion at the gel point (r = 0.8)        = ", flat(step_growth::critical_conversion(f, g, vec({0.8}))));

  // how much of the sample is still free (soluble) as the reaction proceeds
  const auto conversion = vec({0.5, 0.7, 0.75, 0.8, 0.9, 1.0});
  const auto gel = step_growth::sol_gel(conversion, ratio.expand({6}), f, g);
  out.writeln("conversion of A groups   ", flat(conversion));
  out.writeln("weight fraction soluble  ", flat(gel.sol_fraction));
  out.writeln("weight fraction in gel   ", flat(gel.gel_fraction));
}

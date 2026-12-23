#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace spec = pluss::ma::natsci::common::speciation;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::vector<double> v, std::int64_t r, std::int64_t c) { return pluss::make_series(v, {r, c}).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // components: H+ and CO3 2-.  complexes: OH-, HCO3-, H2CO3.  rows = components, columns = complexes
  const auto n = mat({-1, 1, 2,    //  H+  in OH-, HCO3-, H2CO3
                       0, 1, 1}, 2, 3);
  const double ln10 = std::log(10.0);
  const auto ln_k = vec({-14.0 * ln10, 10.33 * ln10, (10.33 + 6.35) * ln10});
  // 0.010 mol/L of carbonate with 0.005 mol/L of strong acid added: totals are [acid, carbonate]
  const auto totals = vec({0.005, 0.010});
  const auto r = spec::solve(n, ln_k, totals);
  const auto h = flat(r.free)[0];
  out.writeln("log10 free H+, CO3 2-  ", flat(r.free.log10()));
  out.writeln("OH-, HCO3-, H2CO3 (mol/L) ", flat(r.complexes));
  out.writeln("pH = ", std::vector<double>{-std::log10(h)});
  out.writeln("largest relative residual ", flat(r.residual), ", iterations ", std::to_string(r.iterations));
}

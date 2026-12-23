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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // components: Cu2+ and NH3.  complexes: Cu(NH3)n 2+ for n = 1..4, with log10 beta = 4.04, 7.47, 10.27, 11.75
  const auto n = mat({1, 1, 1, 1,
                      1, 2, 3, 4}, 2, 4);
  const double ln10 = std::log(10.0);
  const auto ln_k = vec({4.04 * ln10, 7.47 * ln10, 10.27 * ln10, 11.75 * ln10});
  // copper fixed at 1e-3 mol/L, total ammonia from 1e-3 to 1e-1 mol/L (free ligand is the unknown)
  const auto ammonia = std::vector<double>{0.002, 0.005, 0.01, 0.02, 0.05, 0.1};
  const auto totals = vec(ammonia).mul(0.0).add(0.001).unsqueeze(-1).unite(std::vector<pluss::Series>{vec(ammonia).unsqueeze(-1)}, 1);
  const auto r = spec::solve(n, ln_k, totals);
  out.writeln("total NH3         ", ammonia);
  out.writeln("log10 free Cu2+  ", flat(r.free.select(-1, 0).log10()));
  out.writeln("free NH3 (mol/L) ", flat(r.free.select(-1, 1)));
  // fraction of copper in each complex
  const auto frac = r.complexes.div(pluss::series::full({1}, 0.001, pluss::ScalarType::Float64));
  out.writeln("fraction as Cu(NH3)  ", flat(frac.select(-1, 0)));
  out.writeln("fraction as Cu(NH3)2 ", flat(frac.select(-1, 1)));
  out.writeln("fraction as Cu(NH3)3 ", flat(frac.select(-1, 2)));
  out.writeln("fraction as Cu(NH3)4 ", flat(frac.select(-1, 3)));
}

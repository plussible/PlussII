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
  const auto n = mat({-1, 1, 2, 0, 1, 1}, 2, 3);
  const double ln10 = std::log(10.0);
  const auto ln_k = vec({-14.0 * ln10, 10.33 * ln10, (10.33 + 6.35) * ln10});
  // a titration: seven acid additions, each a lane, against 0.010 mol/L of carbonate
  const auto acid = std::vector<double>{0.001, 0.004, 0.0095, 0.010, 0.0105, 0.015, 0.019};
  const auto totals = vec(acid).unsqueeze(-1).unite(std::vector<pluss::Series>{vec(acid).mul(0.0).add(0.010).unsqueeze(-1)}, 1);
  const auto r = spec::solve(n, ln_k, totals);
  const auto h = r.free.select(-1, 0);
  out.writeln("acid added (mol/L) ", acid);
  out.writeln("pH                 ", flat(h.log10().neg()));
  out.writeln("HCO3- (mol/L)      ", flat(r.complexes.select(-1, 1)));
  out.writeln("H2CO3 (mol/L)      ", flat(r.complexes.select(-1, 2)));
  out.writeln("largest residual   ", flat(r.residual.max()));
}

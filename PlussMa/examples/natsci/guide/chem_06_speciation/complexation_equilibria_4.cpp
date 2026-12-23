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
  const auto n = mat({-1, 1, 2, 0, 1, 1}, 2, 3);
  const double ln10 = std::log(10.0);
  const auto ln_k = vec({-14.0 * ln10, 10.33 * ln10, (10.33 + 6.35) * ln10});
  // a pure carbonate solution has no proton excess: the total of H+ is zero, and the solution is still well defined
  const auto pure = spec::solve(n, ln_k, vec({0.0, 0.010}));
  out.writeln("zero proton excess : converged ", pure.converged ? "yes" : "no", ", pH ", flat(pure.free.select(-1, 0).log10().neg()));
  // an excess of base is a negative proton total
  const auto base = spec::solve(n, ln_k, vec({-0.004, 0.010}));
  out.writeln("excess base        : converged ", base.converged ? "yes" : "no", ", pH ", flat(base.free.select(-1, 0).log10().neg()));
  // a component that is a true amount of substance cannot be negative: no solution exists and converged says so
  const auto copper = spec::solve(mat({1.0, 1.0}, 1, 2), vec({1.0, 2.0}), vec({-1.0}));
  out.writeln("negative metal total: converged ", copper.converged ? "yes" : "no");
  // one formation constant too few
  try {
    spec::solve(n, vec({-14.0 * ln10, 10.33 * ln10}), vec({0.005, 0.010}));
  } catch (const pluss::Error &e) {
    out.writeln("short ln_k         : ", e.message());
  }
  // stopping early: with only 5 iterations the solver returns, flagged as not converged
  spec::Options few;
  few.max_iterations = 5;
  const auto r = spec::solve(n, ln_k, vec({0.005, 0.010}), few);
  out.writeln("5 iterations : converged ", r.converged ? "yes" : "no", ", residual ", flat(r.residual), ", pH ", flat(r.free.select(-1, 0).log10().neg()));
  const auto ok = spec::solve(n, ln_k, vec({0.005, 0.010}));
  out.writeln("default      : converged ", ok.converged ? "yes" : "no", ", residual ", flat(ok.residual), ", pH ", flat(ok.free.select(-1, 0).log10().neg()));
}

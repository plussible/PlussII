#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace sensitivity = common::sensitivity;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// logistic growth  y' = r y (1 - y / K)  with p = (r, K): read each parameter as p.select(-1, i).unsqueeze(-1) so it broadcasts against y
static pluss::Series logistic(const pluss::Series &y, const pluss::Series &p) {
  const auto r = p.select(-1, 0).unsqueeze(-1), k = p.select(-1, 1).unsqueeze(-1);
  return r.mul(y).mul(y.div(k).neg().add(1.0));
}

// observe y at the given times with unit noise and report what the data can say about (r, K)
static void report(OutputEngine &out, const char *label, const std::vector<double> &times) {
  const auto p = vec({0.8, 10.0});
  const double horizon = times.back();
  const auto s = sensitivity::trajectory(logistic, vec({1.0}), p, 0.0, horizon, static_cast<std::int64_t>(horizon * 4));
  std::vector<pluss::Series> rows;
  for (const double t : times)
    rows.push_back(s.dydp.select(0, static_cast<std::int64_t>(t * 4)).unsqueeze(0));
  const auto stacked = rows.front().unite(std::vector<pluss::Series>(rows.begin() + 1, rows.end()), 0);   // [T, n, P]
  const auto fim = sensitivity::fisher_information(stacked);
  const auto spectrum = sensitivity::fisher_spectrum(fim);
  out.writeln(label);
  out.writeln("  Fisher information = ", flat(fim));
  out.writeln("  eigenvalues        = ", flat(spectrum), ", numerical rank = ", flat(sensitivity::numerical_rank(spectrum)));
  out.writeln("  Cramer-Rao std (r, K) = ", flat(sensitivity::cramer_rao_std(fim)));
}
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  report(out, "six readings through the growth phase (t = 1 .. 6)", {1, 2, 3, 4, 5, 6});
}

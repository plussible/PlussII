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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // y' = -(a + b) y: only the SUM a + b ever appears, so the two parameters cannot be separated by any data
  const auto decay = [](const pluss::Series &y, const pluss::Series &p) { return y.mul(p.select(-1, 0).add(p.select(-1, 1)).unsqueeze(-1).neg()); };
  const auto s = sensitivity::trajectory(decay, vec({1.0}), vec({0.3, 0.2}), 0.0, 4.0, 4);
  const auto fim = sensitivity::fisher_information(s.dydp);
  const auto spectrum = sensitivity::fisher_spectrum(fim);
  out.writeln("eigenvalues = ", flat(spectrum), ", numerical rank = ", flat(sensitivity::numerical_rank(spectrum)));
  try {
    out.writeln("Cramer-Rao std = ", flat(sensitivity::cramer_rao_std(fim)));
  } catch (const pluss::Error &e) {
    out.writeln("Cramer-Rao bound refused: ", e.message());
  }
}

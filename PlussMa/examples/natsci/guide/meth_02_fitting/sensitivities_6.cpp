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
  try {
    (void)sensitivity::trajectory(logistic, vec({1.0}), vec({0.8, std::nan("")}), 0.0, 3.0, 3);
  } catch (const pluss::Error &e) {
    out.writeln("NaN parameter: ", e.message());
  }
  try {
    (void)sensitivity::trajectory(logistic, vec({1.0}), vec({0.8, 10.0}), 0.0, 3.0, 0);
  } catch (const pluss::Error &e) {
    out.writeln("zero samples:  ", e.message());
  }
  try {
    (void)sensitivity::trajectory(logistic, vec({1.0}), pluss::series::make(0.8).to(pluss::ScalarType::Float64), 0.0, 3.0, 3);
  } catch (const pluss::Error &e) {
    out.writeln("scalar p:      ", e.message());
  }
}

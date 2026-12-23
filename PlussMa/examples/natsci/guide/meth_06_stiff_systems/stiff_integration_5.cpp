#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace stiff = pluss::ma::natsci::common::stiff;

static pluss::Series robertson(const pluss::Series &y) {
  const pluss::Series a = y.select(-1, 0), b = y.select(-1, 1), c = y.select(-1, 2);
  const pluss::Series bc = b.mul(c).mul(1.0e4);
  const pluss::Series bb = b.square().mul(3.0e7);
  return a.mul(-0.04).add(bc).unsqueeze(-1).unite(std::vector<pluss::Series>{a.mul(0.04).sub(bc).sub(bb).unsqueeze(-1), bb.unsqueeze(-1)}, -1);
}
static pluss::Series state(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // y' = -y + sin t has a forcing that depends on time, but the rate function sees only the state.
  // Make time a state variable: s = (y, t) with s' = (-y + sin t, 1).
  const auto forced = [](const pluss::Series &s) {
    const pluss::Series y = s.select(-1, 0), t = s.select(-1, 1);
    return y.neg().add(t.sin()).unsqueeze(-1).unite(std::vector<pluss::Series>{t.mul(0.0).add(1.0).unsqueeze(-1)}, -1);
  };
  const auto r = stiff::integrate(forced, state({0.0, 0.0}), 0.0, 10.0);
  const double exact = 0.5 * (std::sin(10.0) - std::cos(10.0) + std::exp(-10.0));
  out.writeln("y(10) = ", r.y.reshape({-1}).select(0, 0).item<double>(), ", exact ", exact);
  out.writeln("the clock variable ends at ", r.y.reshape({-1}).select(0, 1).item<double>());
}

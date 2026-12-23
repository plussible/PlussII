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
  const pluss::Series y0 = state({1.0, 0.0, 0.0});
  try { stiff::integrate(robertson, y0, 40.0, 0.0); } catch (const pluss::Error &e) { out.writeln("backwards interval: ", e.message()); }
  stiff::Options zero;
  zero.rtol = 0.0;
  try { stiff::integrate(robertson, y0, 0.0, 40.0, zero); } catch (const pluss::Error &e) { out.writeln("zero tolerance: ", e.message()); }
  try { stiff::integrate(robertson, state({1.0, std::nan(""), 0.0}), 0.0, 40.0); } catch (const pluss::Error &e) { out.writeln("NaN start: ", e.message()); }
  try { stiff::integrate_at(robertson, y0, {0.0}); } catch (const pluss::Error &e) { out.writeln("one output time: ", e.message()); }
  try { stiff::integrate_at(robertson, y0, {0.0, 10.0, 5.0}); } catch (const pluss::Error &e) { out.writeln("decreasing times: ", e.message()); }
}

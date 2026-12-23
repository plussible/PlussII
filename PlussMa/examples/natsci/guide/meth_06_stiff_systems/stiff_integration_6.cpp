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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  stiff::Options small;
  small.max_steps = 100;
  const auto r = stiff::integrate(robertson, state({1.0, 0.0, 0.0}), 0.0, 4000.0, small);
  out.writeln("integrate: converged ", r.converged ? "yes" : "no", ", stopped at t = ", r.t, " after ", r.steps, " steps");
  try {
    stiff::integrate_at(robertson, state({1.0, 0.0, 0.0}), {0.0, 40.0, 4000.0}, small);
  } catch (const pluss::Error &e) { out.writeln("integrate_at: ", e.message()); }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace spatial = biology::spatial;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the Brusselator, two species (u, v) with the inhibitor v diffusing 10 times faster than u, on a line of length 40 with periodic ends
  const std::int64_t cells = 200;
  const double length = 40.0, a = 2.0, b = 3.5;
  const auto grid = spatial::box({cells}, {length}, spatial::Boundary::Periodic);
  const auto reaction = [&](const pluss::Series &s) {
    const auto u = s.select(0, 0), v = s.select(0, 1);
    const auto du = u.mul(0.0).add(a).sub(u.mul(b + 1.0)).add(u.square().mul(v));
    const auto dv = u.mul(b).sub(u.square().mul(v));
    return du.unsqueeze(0).unite(std::vector<pluss::Series>{dv.unsqueeze(0)}, 0);
  };
  // start at the uniform state (a, b/a) with a small ripple
  const auto position = pluss::series::arange(0, cells, 1, pluss::ScalarType::Float64).mul(2 * M_PI / cells);
  const auto ripple = position.mul(7.0).sin().mul(0.01).add(position.mul(3.0).cos().mul(0.005)).add(a);
  auto s = ripple.unsqueeze(0).unite(std::vector<pluss::Series>{ripple.mul(0.0).add(b / a).unsqueeze(0)}, 0);
  const auto peaks = [&](const pluss::Series &state) { const auto u = flat(state.select(0, 0)); int n = 0; for (std::int64_t i = 0; i < cells; ++i) if (u[i] > u[(i + cells - 1) % cells] && u[i] >= u[(i + 1) % cells] && u[i] > a * 1.3) ++n; return n; };
  double t = 0.0;
  for (double target : {5.0, 50.0, 150.0}) {
    s = spatial::integrate(s, vec({1.0, 10.0}), grid, reaction, t, target, static_cast<std::int64_t>((target - t) / 0.002));
    t = target;
    const auto u = flat(s.select(0, 0));
    out.writeln("time ", t, ": u ranges over [", *std::min_element(u.begin(), u.end()), ", ", *std::max_element(u.begin(), u.end()), "], peaks of u: ", peaks(s));
  }
}

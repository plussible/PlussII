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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a bistable (Allee) reaction u_t = D u_xx + r u (1 - u)(u - a): the state u = 1 invades u = 0 when a < 1/2 and retreats when a > 1/2, at speed sqrt(r D / 2) (1 - 2a)
  const std::int64_t cells = 400;
  const double length = 80.0, h = length / cells, D = 1.0, r = 1.0;
  const auto grid = spatial::box({cells}, {length});
  for (double a : {0.1, 0.3, 0.5, 0.7}) {
    const auto reaction = [&](const pluss::Series &u) { return u.mul(u.neg().add(1.0)).mul(u.sub(a)).mul(r); };
    std::vector<double> u0(cells, 0.0);
    for (std::int64_t i = 0; i < 200; ++i) u0[i] = 1.0;              // the left half starts at u = 1
    auto u = vec(u0).unsqueeze(0);
    const auto front = [&](const pluss::Series &s) { const auto v = flat(s); std::int64_t i = 0; while (i < cells && v[i] > 0.5) ++i; return i * h; };
    const double x0 = front(u);
    u = spatial::integrate(u, vec({D}), grid, reaction, 0.0, 10.0, 1000);
    const double x1 = front(u);
    u = spatial::integrate(u, vec({D}), grid, reaction, 10.0, 20.0, 1000);
    out.writeln("a = ", a, ": front moved from ", x0, " to ", x1, " to ", front(u), ", speed ", (front(u) - x1) / 10.0, ", theory ", std::sqrt(r * D / 2.0) * (1.0 - 2.0 * a));
  }
}

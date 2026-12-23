#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace spatial = biology::spatial;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a bistable (Allee) reaction u_t = D u_xx + r u (1 - u)(u - a): the state u = 1 invades u = 0 when a < 1/2 and retreats when a > 1/2, at speed sqrt(r D / 2) (1 - 2a)
  const std::int64_t cells = 400;
  const double length = 80.0, h = length / cells, D = 1.0, r = 1.0;
  const auto grid = spatial::box({cells}, {length});
  for (double a : {0.1, 0.3, 0.5, 0.7}) {
    const auto reaction = [&](const pluss::Series &u) { return u.mul(u.neg().add(1.0)).mul(u.sub(a)).mul(r); };
    auto u = pluss::series::arange(0, cells, 1, pluss::ScalarType::Float64).lt(200.0).to(pluss::ScalarType::Float64).unsqueeze(0);   // the left half starts at u = 1
    const auto front = [&](const pluss::Series &s) {   // the first cell at or under one half
      const auto low = s.reshape({-1}).le(0.5);
      return (low.any().item<bool>() ? low.to(pluss::ScalarType::Float64).argmax().item<std::int64_t>() : cells) * h;
    };
    const double x0 = front(u);
    u = spatial::integrate(u, vec({D}), grid, reaction, 0.0, 10.0, 1000);
    const double x1 = front(u);
    u = spatial::integrate(u, vec({D}), grid, reaction, 10.0, 20.0, 1000);
    out.writeln("a = ", a, ": front moved from ", x0, " to ", x1, " to ", front(u), ", speed ", (front(u) - x1) / 10.0, ", theory ", std::sqrt(r * D / 2.0) * (1.0 - 2.0 * a));
  }
}

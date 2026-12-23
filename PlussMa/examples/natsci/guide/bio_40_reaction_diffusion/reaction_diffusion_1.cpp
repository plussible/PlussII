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
  // one species diffusing (D = 0.5) on a line of length 10 with 100 cells; start with a unit amount in the middle
  const std::int64_t cells = 100;
  const double length = 10.0, h = length / cells, D = 0.5;
  const auto start = pluss::series::arange(0, cells, 1, pluss::ScalarType::Float64).eq(static_cast<double>(cells / 2)).to(pluss::ScalarType::Float64).mul(1.0 / h).unsqueeze(0);  // total amount 1; species axis first: shape [1, cells]
  const auto amount = [&](const pluss::Series &u) { return u.sum().item<double>() * h; };
  const auto spread = [&](const pluss::Series &u) {             // standard deviation of the distribution
    const auto v = u.reshape({cells}), x = pluss::series::arange(0, cells, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
    const double m = v.mul(h).sum().item<double>();
    const double x0 = v.mul(h).mul(x).sum().item<double>() / m;
    return std::sqrt(v.mul(h).mul(x.sub(x0).square()).sum().item<double>() / m);
  };
  for (const auto &[name, kind] : {std::pair<const char *, spatial::Boundary>{"no-flux walls", spatial::Boundary::Neumann}, {"absorbing walls", spatial::Boundary::Dirichlet}}) {
    const auto grid = spatial::box({cells}, {length}, kind);
    out.writeln(name, ": ");
    for (double t : {0.0, 1.0, 4.0, 16.0}) {
      const auto u = t == 0.0 ? start : spatial::integrate(start, vec({D}), grid, nullptr, 0.0, t, static_cast<std::int64_t>(t / 0.004));
      if (t > 0 && t < 5) out.writeln("  time ", t, ": amount ", amount(u), ", spread ", spread(u), ", free-space value sqrt(2 D t) = ", std::sqrt(2 * D * t));
      else out.writeln("  time ", t, ": amount ", amount(u), ", spread ", spread(u));
    }
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace stiff = pluss::ma::natsci::common::stiff;

static pluss::Series robertson(const pluss::Series &y) {
  const pluss::Series a = y.select(-1, 0), b = y.select(-1, 1), c = y.select(-1, 2);
  const pluss::Series bc = b.mul(c).mul(1.0e4);
  const pluss::Series bb = b.square().mul(3.0e7);
  return a.mul(-0.04).add(bc).unsqueeze(-1).unite(std::vector<pluss::Series>{a.mul(0.04).sub(bc).sub(bb).unsqueeze(-1), bb.unsqueeze(-1)}, -1);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  const pluss::Series y0 = pluss::make_series(std::vector<double>{1.0, 0.0, 0.0}, {3}).to(pluss::ScalarType::Float64);
  const std::vector<double> times{0.0, 0.4, 4.0, 40.0, 400.0, 4000.0};
  const pluss::Series path = stiff::integrate_at(robertson, y0, times);  // [6, 3]: the state at each requested time
  out.writeln("     t        y1          y2          y3");
  for (std::size_t i = 0; i < times.size(); ++i)
    out.writeln(times[i], "   ", path.select(0, static_cast<std::int64_t>(i)).select(0, 0).item<double>(), "   ", path.select(0, static_cast<std::int64_t>(i)).select(0, 1).item<double>(), "   ",
                path.select(0, static_cast<std::int64_t>(i)).select(0, 2).item<double>());
}

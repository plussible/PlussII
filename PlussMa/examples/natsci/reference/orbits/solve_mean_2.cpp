#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.sci(3));
  const auto m = pluss::series::arange(0, 13, 1, pluss::ScalarType::Float64).mul(std::numbers::pi / 6.0);
  const auto e = pluss::series::full_like(m, 0.7);
  const auto r = astro::solve_mean(e, m);
  const auto resid = r.anomaly.sub(r.anomaly.sin().mul(0.7)).sub(m).abs().amax();
  out.writeln("largest |E - e sin E - M| =", resid.item<double>(), " over", m.numel(), "angles");
}

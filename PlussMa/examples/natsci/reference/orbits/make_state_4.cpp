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
  try {
    astro::make_state(length(pluss::make_series({7.0e6, 0.0})), speed(pluss::make_series({0.0, 7.5e3})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    astro::make_state(length(pluss::make_series({7.0e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 7.5e3, 0.0, 0.0, 7.5e3, 0.0}).reshape({2, 3})));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace units = common::units;
namespace dynamics = common::dynamics;
using pluss::Series;
using Energy2 = common::DimensionPower<common::Speed, 2>;   // energy per unit mass, (m/s)^2
static std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }
static Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// a mass on a spring, omega = 2: x' = v, v' = -omega^2 x, integrated with the shared RK4 engine and recorded every 0.25 s
static common::Trajectory<common::Time> oscillator(std::int64_t steps_per_sample, double horizon) {
  const double omega = 2.0;
  const auto rate = [=](const Series &y) { return y.select(-1, 1).unsqueeze(-1).unite(std::vector<Series>{y.select(-1, 0).mul(-omega * omega).unsqueeze(-1)}, -1); };
  const auto samples = static_cast<std::int64_t>(horizon / 0.25);
  const auto run = dynamics::trajectory(rate, vec({1.0, 0.0}), 0.0, horizon, samples, steps_per_sample);
  const auto position = common::field("position", common::SeriesQuantity<common::Length>::from_si(run.states.select(-1, 0)), "x");
  const auto speed = common::field("speed", common::SeriesQuantity<common::Speed>::from_si(run.states.select(-1, 1)), "v");
  return common::path(common::SeriesQuantity<common::Time>::from_si(run.times), common::states(position, speed));
}
static Series energy(const common::Trajectory<common::Time> &orbit) {
  const double omega2 = 4.0;
  const auto x = orbit.state().get<common::Length>("position").si_value(), v = orbit.state().get<common::Speed>("speed").si_value();
  return v.square().mul(0.5).add(x.square().mul(0.5 * omega2));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // drift is measured against a scale YOU choose: the scale must be the size of the invariant, not a unit-dependent epsilon
  const auto orbit = oscillator(2, 10.0);
  const Series e = energy(orbit);
  const auto ref = common::SeriesQuantity<Energy2>::from_si(e.mul(0.0).add(e.select(0, 0)));
  const auto cur = common::SeriesQuantity<Energy2>::from_si(e);
  for (const double s : {2.0, 0.002}) {
    const auto d = common::drift(ref, cur, common::ScalarQuantity<Energy2>::from_si(s));
    out.writeln("scale = ", s, ":  largest scaled drift = ", d.scaled.si_value().max().item<double>());
  }
  try {
    (void)common::drift(ref, cur, common::ScalarQuantity<Energy2>::from_si(0.0));
  } catch (const pluss::Error &e) {
    out.writeln("zero scale: ", e.message());
  }
}

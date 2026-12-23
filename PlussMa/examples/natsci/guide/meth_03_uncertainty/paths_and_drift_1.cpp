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
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto orbit = oscillator(50, 2.0);
  out.writeln("samples along the path: ", orbit.steps(), ", ordered: ", orbit.ordered() ? "yes" : "no");
  out.writeln("time     ", flat(orbit.coordinate().si_value()));
  out.writeln("position ", flat(orbit.state().get<common::Length>("position").si_value()));
  out.writeln("speed    ", flat(orbit.state().get<common::Speed>("speed").si_value()));
  out.writeln("fields: ", orbit.state().size(), ", flat state shape: ", orbit.state().flat().sizes());
}

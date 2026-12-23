#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace quantum = pluss::ma::natsci::physics::quantum;

static pluss::Series cx(const std::vector<double> &re, const std::vector<double> &im, const std::vector<std::int64_t> &shape) {
  const auto f64 = pluss::ScalarType::Float64;
  return pluss::series::complex(pluss::make_series(re, shape).to(f64), pluss::make_series(im, shape).to(f64));
}
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a resonantly driven atom that also decays (rate gamma = 0.5, drive omega = 2): the population settles to a steady value
  const double gamma = 0.5, omega = 2.0;
  const auto upper = quantum::ket(cx({0.0, 1.0}, {0.0, 0.0}, {2}));
  const auto h = quantum::op(cx({0.0, omega / 2.0, omega / 2.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto fall = quantum::op(cx({0.0, std::sqrt(gamma), 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto in_upper = quantum::op(cx({0.0, 0.0, 0.0, 1.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto times = vec({0.0, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0});
  const auto states = quantum::lindblad(h, quantum::density(upper), times, {fall});
  out.writeln("time                           ", flat(times));
  out.writeln("population of the upper level  ", flat(quantum::expect(in_upper, states).real()));
  out.writeln("steady state omega^2/4 / (omega^2/4*2 + gamma^2/4) = ", (omega * omega / 4.0) / (omega * omega / 2.0 + gamma * gamma / 4.0));
}

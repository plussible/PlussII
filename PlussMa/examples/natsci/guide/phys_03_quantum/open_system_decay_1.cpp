#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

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
  // an excited two-level atom that emits light and falls to its lower level at rate gamma = 0.5; no driving field
  const auto upper = quantum::ket(cx({0.0, 1.0}, {0.0, 0.0}, {2}));
  const double gamma = 0.5;
  const auto fall = quantum::op(cx({0.0, std::sqrt(gamma), 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));   // sqrt(gamma) |0><1|
  const auto no_field = quantum::op(cx({0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto rho = quantum::density(upper);

  const auto times = vec({0.0, 1.0, 2.0, 4.0, 8.0});
  const auto states = quantum::lindblad(no_field, rho, times, {fall});
  const auto in_upper = quantum::op(cx({0.0, 0.0, 0.0, 1.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));   // projector onto the upper level
  const auto population = quantum::expect(in_upper, states).real();
  out.writeln("time                          ", flat(times));
  out.writeln("probability of the upper level ", flat(population));
  std::vector<double> exact;
  for (double t : flat(times)) exact.push_back(std::exp(-gamma * t));
  out.writeln("exact exp(-gamma t)            ", exact);
  out.writeln("purity (1 = a definite state)  ", flat(quantum::purity(states)));
}

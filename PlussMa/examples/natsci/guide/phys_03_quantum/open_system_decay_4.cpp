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
  // the jump operator of decay at rate gamma is sqrt(gamma) |0><1|. Passing |0><1| itself means a rate of one, whatever gamma is
  const double gamma = 0.5;
  const auto upper = quantum::ket(cx({0.0, 1.0}, {0.0, 0.0}, {2}));
  const auto no_field = quantum::op(cx({0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto in_upper = quantum::op(cx({0.0, 0.0, 0.0, 1.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto times = vec({0.0, 1.0, 2.0, 4.0});
  const auto rho = quantum::density(upper);
  const auto right = quantum::op(cx({0.0, std::sqrt(gamma), 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  const auto wrong = quantum::op(cx({0.0, 1.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2}));
  out.writeln("time                          ", flat(times));
  out.writeln("sqrt(gamma) |0><1|            ", flat(quantum::expect(in_upper, quantum::lindblad(no_field, rho, times, {right})).real()));
  out.writeln("|0><1| (rate 1 by mistake)    ", flat(quantum::expect(in_upper, quantum::lindblad(no_field, rho, times, {wrong})).real()));
  out.writeln("exact exp(-gamma t)           ", std::vector<double>{1.0, std::exp(-gamma), std::exp(-2 * gamma), std::exp(-4 * gamma)});
}

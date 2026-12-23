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
  // an off-resonance drive: H = (delta / 2) sigma_z + (omega / 2) sigma_x. The atom never gets fully excited: the peak probability is omega^2 / (omega^2 + delta^2)
  const auto lower = quantum::ket(cx({1.0, 0.0}, {0.0, 0.0}, {2}));
  const auto sx = cx({0.0, 1.0, 1.0, 0.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2});
  const auto sz = cx({1.0, 0.0, 0.0, -1.0}, {0.0, 0.0, 0.0, 0.0}, {2, 2});
  const double omega = 2.0;
  const auto t = pluss::series::arange(0, 401, 1, pluss::ScalarType::Float64).mul(0.02);
  for (double delta : {0.0, 1.0, 2.0, 4.0}) {
    const auto h = quantum::op(sx.mul(omega / 2.0).add(sz.mul(delta / 2.0)));
    const auto p = flat(quantum::prob(quantum::schrod(h, lower, t)).select(-1, 1));
    out.writeln("detuning ", delta, ": peak probability of the upper level = ", *std::max_element(p.begin(), p.end()), ", predicted ", omega * omega / (omega * omega + delta * delta));
  }
}

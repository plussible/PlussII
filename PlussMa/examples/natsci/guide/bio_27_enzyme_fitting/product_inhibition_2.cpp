#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace fitting = biology::systems::enzyme_fitting;
namespace enzymes = biology::systems::enzymes;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

static pluss::Series inhibited(const pluss::Series &times, const pluss::Series &s0, double noise) {
  const double vmax = 1.1, km = 1.8, kp = 0.6;
  const auto t = flat(times);
  std::vector<pluss::Series> columns;
  pluss::Series s = s0;
  double now = 0.0;
  for (double next : t) {
    const auto rate = [&](const pluss::Series &x) { return x.mul(-vmax).div(x.sub(s0).neg().div(kp).add(1.0).mul(km).add(x)); };
    s = dynamics::simulate(rate, s, now, next, 200);
    now = next;
    columns.push_back(s.unsqueeze(1));
  }
  const pluss::Series clean = columns[0].unite(std::vector<pluss::Series>(columns.begin() + 1, columns.end()), 1);
  return clean.add(pluss::series::randn({clean.size(0), clean.size(1)}, pluss::ScalarType::Float64, 11).mul(noise));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.5, 8.0, 10.0});
  data.initial = vec({0.4, 1.0, 2.5, 6.0});
  data.substrate = inhibited(data.times, data.initial, 0.01);

  // the same inhibited data fitted two ways: without product inhibition (two parameters) and with it (three)
  const auto plain = fitting::fit_integrated(data, fitting::initial_guess(data));
  const auto full = fitting::fit_product_inhibition(data, fitting::initial_guess(data, true));
  out.writeln("two-parameter fit (Vmax, Km)    ", flat(plain.fit.beta));
  out.writeln("three-parameter fit (Vmax, Km, Kp) ", flat(full.fit.beta));
  const double s2 = flat(plain.fit.sse)[0], s3 = flat(full.fit.sse)[0];
  out.writeln("sum of squares, two vs three  ", std::vector<double>{s2, s3});
  out.writeln("ratio                         ", std::vector<double>{s2 / s3});
  // the F statistic for one extra parameter: how much better per degree of freedom the larger model fits
  const double n = static_cast<double>(plain.fit.observations);
  out.writeln("F statistic (1, n - 3)        ", std::vector<double>{(s2 - s3) / (s3 / (n - 3.0))});
  out.writeln("rms residual, two vs three    ", std::vector<double>{std::sqrt(s2 / n), std::sqrt(s3 / n)});
}

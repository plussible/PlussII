#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace diffusion = biology::biophysics::diffusion;
namespace spatial = biology::spatial;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // simulate the front on a line of 400 cells, length 100, started from a step of u = 1 on the left; D = 1, r = 1. The front is where u crosses one half
  const auto grid = spatial::box({400}, {100.0});
  auto u = pluss::series::arange(0, 400, 1, pluss::ScalarType::Float64).lt(40.0).to(pluss::ScalarType::Float64).reshape({1, 400});    // one species, 400 cells
  const auto reaction = [](const pluss::Series &v) { return diffusion::fisher_kpp_reaction(v, 1.0); };
  const auto position = [&](const pluss::Series &field) {
    const auto f = field.reshape({-1});
    const auto below = f.lt(0.5);
    if (!below.any().item<bool>()) return 100.0;
    const auto i = below.to(pluss::ScalarType::Float64).argmax().item<std::int64_t>();   // the first cell under one half
    const auto left = f.select(0, i - 1), right = f.select(0, i);
    return left.sub(0.5).div(left.sub(right)).add(static_cast<double>(i - 1)).mul(0.25).item<double>();
  };
  double previous_time = 0.0, previous_x = position(u);
  for (double t : {10.0, 20.0, 30.0, 40.0}) {
    u = spatial::integrate(u, vec({1.0}), grid, reaction, previous_time, t, 4000);
    const double x = position(u);
    out.writeln("t = ", t, ": front at ", x, ", speed over the last 10 time units ", (x - previous_x) / (t - previous_time));
    previous_time = t; previous_x = x;
  }
  out.writeln("predicted speed 2 sqrt(D r) = ", diffusion::fisher_kpp_min_speed(1.0, 1.0));
}

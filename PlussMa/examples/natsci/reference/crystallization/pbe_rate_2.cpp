#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace cr = pluss::subsp::natsci::chemistry::crystallization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace cr = chemistry::crystallization;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  namespace pbe = pluss::subsp::natsci::common::population_balance;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double kb = cr::boltzmann();
  // a continuous crystallizer: residence time 600 s, feed 5 and saturation 2 kg/m^3, growth G = 1e-6 (c - c_sat), birth B = 1e10 (c - c_sat) mu_3
  const auto crystallizer = [] {
    cr::Msmpr p;
    p.residence_time = 600.0;
    p.feed_concentration = 5.0;
    p.saturation = 2.0;
    p.growth_constant = 1e-6;
    p.growth_order = 1.0;
    p.nucleation_constant = 1e10;
    p.nucleation_order = 1.0;
    p.magma_order = 1.0;
    p.crystal_density = 2000.0;
    p.shape_factor = 0.5;
    return p;
  };
  const auto one = pluss::series::zeros({}, f64);
  // the nucleation of a droplet of water vapour: interfacial energy 0.072 J/m^2, molecular volume 3.0e-29 m^3 at 293 K
  const double gamma = 0.072, volume = 3.0e-29, temperature = 293.0;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = crystallizer();
  const auto s = cr::steady_state(one, p);
  const double mean = s.growth.item<double>() * 600.0;
  const auto grid = pbe::uniform_grid(0.0, 10.0 * mean, 100);
  const auto n = cr::exponential_density(pluss::series::make(grid.centers), s.n0, s.growth, 600.0);
  const auto start = s.concentration.unsqueeze(0).unite(std::vector<pluss::Series>{n.mul(1.1)}, 0);
  const dynamics::RateFn rate = [&](const pluss::Series &y) { return cr::pbe_rate(y, grid, p); };
  const double steady_mu3 = cr::steady_moment(s.n0, s.growth, 600.0, 3).item<double>();
  auto y = start;
  double t = 0.0;
  for (const double stop : {0.0, 3000.0, 6000.0}) {
    if (stop > t) y = pbe::ssprk3(rate, y, t, stop, static_cast<std::int64_t>((stop - t) / 20.0));
    t = stop;
    out.writeln("t / tau =", stop / 600.0, " mu3 / steady mu3 =", flat(pbe::moment(y.slice(0, 1, 101, 1), grid, 3.0))[0] / steady_mu3, " c =", flat(y.select(0, 0))[0]);
  }
}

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
  out.print_defaults(PrintOptions{}.sci(6));
  const auto s = cr::steady_state(one, crystallizer());
  const double mean = s.growth.item<double>() * 600.0;
  const auto l = pluss::series::arange(0, 20001, 1, f64).mul(mean * 20.0 / 20000.0);
  const auto n = cr::exponential_density(l, s.n0, s.growth, 600.0);
  const auto weight = l.square().mul(n);
  const double dl = mean * 20.0 / 20000.0;
  const double trapezoid = (flat(weight.sum())[0] - 0.5 * flat(weight.select(0, 0))[0] - 0.5 * flat(weight.select(0, 20000))[0]) * dl;
  out.writeln("trapezoid sum =", trapezoid, " closed form =", cr::steady_moment(s.n0, s.growth, 600.0, 2).item<double>());
}

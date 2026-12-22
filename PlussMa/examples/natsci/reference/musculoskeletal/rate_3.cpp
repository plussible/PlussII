#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
  namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  // a forearm as a uniform rod of 1.5 kg and 0.3 m, driven by muscles of 150 N and 100 N maximum force
  const auto mass = pluss::make_series({1.5}), length = pluss::make_series({0.3});
  const auto forearm = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto max_force = pluss::make_series({150.0, 100.0});
  const mus::Params mp{.max_isometric_force = max_force};
  const auto a = pluss::make_series({0.3, 0.1});
  const auto s = ms::equilibrium_state(moments, mp, pluss::make_series({0.5}), a);
  const auto burst = ms::rate(forearm, moments, mp, max_force, s, pluss::make_series({1.0, 0.1}));
  out.writeln("activation rates with a flexor burst =", burst.a.items<double>());
  const auto free_hand = ms::rate(forearm, moments, mp, max_force, s, a);
  const auto loaded = ms::rate(forearm, moments, mp, max_force, s, a, pluss::make_series({0.0, -20.0}));
  out.writeln("acceleration without and with the load =", free_hand.qd.items<double>(), loaded.qd.items<double>());
}

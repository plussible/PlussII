#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // a uniform rod of 3 kg and 0.6 m: centre of mass at the middle, inertia m l^2 / 12 about it
  const auto mass = pluss::make_series({3.0}), length = pluss::make_series({0.6});
  const auto rod = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto hold = [&](double, const pluss::Series &q, const pluss::Series &qd) {
    return ch::bias_forces(rod, q, qd).sub(q.sub(0.5).mul(50.0)).sub(qd.mul(10.0));
  };
  const auto path = ch::simulate(rod, hold, pluss::make_series({0.0}), pluss::make_series({0.0}), 0.0, 3.0, 300);
  for (std::size_t i : {0, 30, 100, 300})
    out.writeln("t =", path.times[i], " angle =", path.q[i].reshape({-1}).select(0, 0));
}

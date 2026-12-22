#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto passive = [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); };
  const auto q0 = pluss::make_series({0.2, 1.0}), qd0 = pluss::make_series({0.0, 0.0});
  const auto path = ch::simulate(limb, passive, q0, qd0, 0.0, 2.0, 1000);
  const double start = ch::energy(limb, q0, qd0).total().item<double>();
  for (std::size_t i : {0, 500, 1000})
    out.writeln("t =", path.times[i], " energy drift =", ch::energy(limb, path.q[i], path.qd[i]).total().item<double>() - start);
}

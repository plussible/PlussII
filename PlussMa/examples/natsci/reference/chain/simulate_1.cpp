#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // a point mass of 1 kg at the end of a massless 1 m link: centre of mass at the end, no inertia about it
  const auto bob = ch::make(pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({0.0}));
  const double w = std::sqrt(9.80665), q0 = -std::numbers::pi / 2.0 + 0.01;
  const auto passive = [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); };
  const auto path = ch::simulate(bob, passive, pluss::make_series({q0}), pluss::make_series({0.0}), 0.0, 2.0, 200);
  out.writeln("steps =", path.times.size() - 1);
  for (std::size_t i : {50, 100, 200})
    out.writeln("t =", path.times[i], " difference from the small-angle solution =", path.q[i].items<double>()[0] - (-std::numbers::pi / 2.0 + 0.01 * std::cos(w * path.times[i])));
}

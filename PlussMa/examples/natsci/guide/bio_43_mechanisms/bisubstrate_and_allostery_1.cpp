#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace enzymes = natsci::biology::systems::enzymes;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
static enzymes::Step step(int from, int to, double k, int species = -1, double sign = 0.0) { enzymes::Step s; s.from = from; s.to = to; s.k = k; s.species = species; s.product_sign = sign; return s; }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // initial-rate formulas for two substrates A and B. A double-reciprocal plot of 1/v against 1/A at fixed B has slope
  // (Kia Kb / Vmax) / B ... for ordered and random mechanisms the slope depends on B (lines intersect), for ping-pong it does not (parallel lines)
  const double vmax = 10.0;
  const auto slope = [&](auto v, double b) {                    // slope of 1/v against 1/A between A = 1 and A = 2, at substrate B = b
    const auto a = vec({1.0, 2.0});
    const auto inv = flat(v(a, vec({b, b})).reciprocal());
    return (inv[0] - inv[1]) / (1.0 / 1.0 - 1.0 / 2.0);
  };
  const auto ordered = [&](const pluss::Series &a, const pluss::Series &b) { return enzymes::ordered_bibi_rapid(a, b, vmax, 2.0, 3.0); };
  const auto random = [&](const pluss::Series &a, const pluss::Series &b) { return enzymes::random_bibi_rapid(a, b, vmax, 2.0, 3.0, 0.5); };
  const auto pingpong = [&](const pluss::Series &a, const pluss::Series &b) { return enzymes::pingpong_bibi(a, b, vmax, 1.5, 4.0); };
  for (double b : {1.0, 4.0, 16.0})
    out.writeln("B = ", b, ": slope of 1/v against 1/A: ordered ", slope(ordered, b), ", random ", slope(random, b), ", ping-pong ", slope(pingpong, b));
}

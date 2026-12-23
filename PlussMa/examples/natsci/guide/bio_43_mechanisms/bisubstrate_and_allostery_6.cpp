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
  // ping-pong takes apparent constants and the combined Vmax = Et kcat1 kcat2 / (kcat1 + kcat2), not the larger of the two rate constants
  const double et = 1.0, kcat1 = 6.0, kcat2 = 3.0;
  const auto a = vec({2.0}), b = vec({2.0});
  out.writeln("Vmax from the formula        = ", et * kcat1 * kcat2 / (kcat1 + kcat2));
  out.writeln("velocity with that Vmax      = ", flat(enzymes::pingpong_bibi(a, b, et * kcat1 * kcat2 / (kcat1 + kcat2), 1.0, 1.0))[0]);
  out.writeln("velocity with Vmax = Et kcat1 = ", flat(enzymes::pingpong_bibi(a, b, et * kcat1, 1.0, 1.0))[0], "  (too large by the factor ", (et * kcat1) / (et * kcat1 * kcat2 / (kcat1 + kcat2)), ")");
  // a step whose species index points past the concentration vector (here species 1, with a vector that holds only the substrate)
  const enzymes::Mechanism bad{2, {step(0, 1, 10.0, 1), step(1, 0, 1.0), step(1, 0, 0.5, -1, 1.0)}};
  try {
    out.writeln("turnover: ", flat(enzymes::turnover(bad, vec({0.5}).unsqueeze(0)))[0]);
  } catch (const pluss::Error &e) { out.writeln("error: ", e.message()); }
}

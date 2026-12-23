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
  // add a second, dead-end step: ES + S -> ES2 (kon = 8) and back (koff = 2), a complex that does not turn over
  const enzymes::Mechanism inhibited{3, {step(0, 1, 10.0, 0), step(1, 0, 1.0), step(1, 0, 0.5, -1, 1.0), step(1, 2, 8.0, 0), step(2, 1, 2.0)}};
  const auto s = vec({0.05, 0.1, 0.1936, 0.3, 0.5, 1.0, 2.0, 5.0, 20.0}).unsqueeze(-1);
  out.writeln("substrate        ", flat(s));
  out.writeln("turnover         ", flat(enzymes::turnover(inhibited, s)));
  const auto pi = enzymes::steady_state(inhibited, s);
  out.writeln("fraction as ES2  ", flat(pi.select(-1, 2)));
  const auto v = flat(enzymes::turnover(inhibited, s));
  out.writeln("the rate peaks near ", flat(s)[std::max_element(v.begin(), v.end()) - v.begin()], " and falls at higher substrate (substrate inhibition)");
  out.writeln("closed form sqrt(Km Ksi) = ", std::sqrt(0.15 * 0.25), " for the optimum with Km = 0.15 and Ksi = koff/kon = 0.25");
}

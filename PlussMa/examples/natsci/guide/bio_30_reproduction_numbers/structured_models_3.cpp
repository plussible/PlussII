#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace epi = biology::epidemiology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a vector-borne disease: infected hosts I and vectors V, susceptible hosts S and vectors M. R0 is the square root of the product of the two transmission loops
  epi::VectorHostParams p;
  p.beta_s = 0.8; p.beta_m = 0.6; p.b = 0.1; p.c = 0.4; p.gamma = 0.2;
  const auto dfe = vec({0.0, 0.0, 1.0, 1.0});
  out.writeln("R0 from the next-generation matrix ", flat(epi::reproduction_number(epi::vector_host_split(p), dfe)));
  out.writeln("closed form sqrt(bs bm / ((b + g) c)) ", std::vector<double>{std::sqrt(0.8 * 0.6 / ((0.1 + 0.2) * 0.4))});
  // introduce a few infected hosts and follow the epidemic
  const auto rate = [&](const pluss::Series &x) { return epi::vector_host_rate(x, p); };
  for (double t : {0.0, 20.0, 60.0, 200.0})
    out.writeln("t = ", std::vector<double>{t}, "  (I, V, S, M) ", flat(t == 0.0 ? vec({0.01, 0.0, 0.99, 1.0}) : dynamics::simulate(rate, vec({0.01, 0.0, 0.99, 1.0}), 0.0, t, 8000)));
  // below threshold: halve the vector biting rate and the infection dies out
  epi::VectorHostParams weak = p;
  weak.beta_s = 0.2;
  weak.beta_m = 0.15;
  out.writeln("R0 with weaker biting      ", flat(epi::reproduction_number(epi::vector_host_split(weak), dfe)));
}

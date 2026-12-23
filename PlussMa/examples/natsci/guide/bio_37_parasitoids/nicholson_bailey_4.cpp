#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace parasitoid = biology::population::parasitoid;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the state is a pair (hosts, parasitoids) on the LAST axis: reversing the order swaps the roles
  const double lambda = 2.0, a = 0.05, c = 1.0;
  const auto eq = parasitoid::nicholson_bailey_equilibrium(lambda, a, c, vec({0.0}));
  const auto good = parasitoid::nicholson_bailey(eq, lambda, a, c);
  const auto swapped = parasitoid::nicholson_bailey(vec({flat(eq)[1], flat(eq)[0]}), lambda, a, c);
  out.writeln("equilibrium (hosts, parasitoids) = ", flat(eq), "; one step later ", flat(good));
  out.writeln("same numbers entered as (parasitoids, hosts); one step later ", flat(swapped));
  // a state with the wrong number of components is not a pair at all
  try {
    parasitoid::nicholson_bailey(vec({1.0, 2.0, 3.0}), lambda, a, c);
    out.writeln("three components accepted, result ", flat(parasitoid::nicholson_bailey(vec({1.0, 2.0, 3.0}), lambda, a, c)));
  } catch (const pluss::Error &e) { out.writeln("error: ", e.message()); }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace crystallization = chemistry::crystallization;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // an Avrami fit needs fractions strictly between 0 and 1: a point at 1 (finished) carries no information about the exponent and is outside its range
  const auto t = vec({1.0, 2.0, 3.0, 4.0, 5.0});
  const auto f = crystallization::jmak_fraction(t, 0.05, 2.0);
  const auto fit = crystallization::avrami_fit(t, f);
  out.writeln("fractions               ", flat(f));
  out.writeln("exponent ", flat(fit.exponent), ", rate ", flat(fit.rate));
  const auto done = vec({0.05, 0.3, 0.8, 1.0, 1.0});
  try {
    const auto fit2 = crystallization::avrami_fit(t, done);
    out.writeln("with two points at 1.0: exponent ", flat(fit2.exponent), ", rate ", flat(fit2.rate));
  } catch (const pluss::Error &e) {
    out.writeln("with two points at 1.0: ", e.message());
  }
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace pk = biology::pharmacokinetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // oral doses of 100 with three absorption rates ka, all eliminated at ke = 0.3 per hour: the concentration curve for each, at once
  const auto t = vec({0.5, 1.0, 2.0, 3.0, 4.0, 6.0, 10.0, 16.0});
  out.writeln("hours       ", flat(t));
  for (double ka : {0.5, 1.5, 6.0}) out.writeln("ka = ", ka, "   ", flat(pk::bateman(t, 100.0, ka, 0.3)));
  // the special case ka = ke has its own formula, dose ka t exp(-ka t)
  out.writeln("ka = ke = 0.3 ", flat(pk::bateman(t, 100.0, 0.3, 0.3)));
  out.writeln("elimination half-life for ke = 0.3 (hours) = ", flat(pk::half_life(vec({0.3}))));
}

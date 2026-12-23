#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace growth = biology::population::growth;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the birth-death form of the Allee effect: births b0 n / (b1 + n), deaths d + c n; the rate is negative when the population is too sparse and again when it is overcrowded
  const auto n = vec({0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 40.0});
  out.writeln("size                  ", flat(n));
  out.writeln("rate dn/dt             ", flat(growth::allee_birth_death_rate(n, 4.0, 2.0, 0.5, 0.15)));
  // the theta-logistic rate for a population at half capacity as theta increases
  const auto half = vec({5.0, 5.0, 5.0, 5.0});
  out.writeln("theta                 ", flat(vec({0.25, 0.5, 1.0, 4.0})));
  out.writeln("theta-logistic rate   ", flat(growth::theta_logistic_rate(half, 0.7, 10.0, vec({0.25, 0.5, 1.0, 4.0}))));
}

#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace bd = biology::population::birth_death;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a population of at most 20 animals. Each breeds at rate 0.6 while there is room; each dies at rate 0.5.
  const int capacity = 20;
  const auto size = pluss::series::arange(0, capacity + 1, 1, pluss::ScalarType::Float64);
  const auto births = pluss::series::where(size.eq(static_cast<double>(capacity)), size.mul(0.0), size.mul(0.6)), deaths = size.mul(0.5);
  const auto q = bd::generator(births, deaths);
  const auto tau = flat(bd::mean_time_to_extinction(q));
  out.writeln("expected time to extinction from 1, 5, 10, 20 animals: ", std::vector<double>{tau[0], tau[4], tau[9], tau[19]});
  const auto qsd = bd::quasi_stationary(q);
  out.writeln("quasi-stationary extinction rate = ", flat(qsd.decay_rate));
  const auto mode = flat(qsd.distribution);
  out.writeln("probability of 1, 10, 20 animals in the quasi-stationary state: ", std::vector<double>{mode[0], mode[9], mode[19]});

  // the unbounded linear process: extinction chance for a founder group of 1 and of 5
  out.writeln("ultimate extinction, birth 0.6 death 0.5, from 1 and from 5 = ",
              std::vector<double>{bd::linear_ultimate_extinction(1, 0.6, 0.5), bd::linear_ultimate_extinction(5, 0.6, 0.5)});
  // extinction chance by time t for 5 founders
  out.writeln("extinct by t = 5, 20, 100: ", flat(bd::linear_extinction_probability(vec({5.0, 5.0, 5.0}), 0.6, 0.5, vec({5.0, 20.0, 100.0}))));
}

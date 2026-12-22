#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mu = ages.mul(0.0).add(0.2);
  const auto beta = ages.ge(2.0).to(pluss::ScalarType::Float64).mul(1.0);
  const auto t = age::euler_lotka(mu, beta, grid);
  const auto l = age::survivorship(mu, grid);
  out.writeln("r =", t.r.item<double>(), " R0 =", t.r0.item<double>(), " generation time =", t.cohort_generation_time.item<double>());
  out.writeln("integral beta l exp(-r a) =", age::total(beta.mul(l).mul(ages.mul(t.r).neg().exp()), grid).item<double>());
}

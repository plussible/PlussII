#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ssa = pluss::ma::natsci::common::ssa;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  const pluss::Series nu = pluss::series::make({1.0, -1.0}, {2, 1});
  const pluss::Series x0 = pluss::series::full({4, 1}, 5.0, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const auto propensity = [](const pluss::Series &x) { return x.mul(0.0).add(5.0).unite(std::vector<pluss::Series>{x.mul(0.5)}, -1); };
  for (std::int64_t budget : {8, 1000000}) {
    ssa::SsaOptions options;
    options.max_events = budget;
    options.seed = 3;
    const auto run = ssa::gillespie(propensity, nu, x0, 50.0, options);
    out.writeln("max_events = ", budget, ": completed ", run.completed ? "yes" : "no", ", most events in one run ", run.events.max().item<double>(), ", mean copies ", run.state.mean().item<double>());
  }
}

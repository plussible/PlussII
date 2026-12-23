#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ssa = pluss::ma::natsci::common::ssa;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // one species X, two reactions: immigration (0 -> X) at rate k and death (X -> 0) at rate g x
  const double k = 5.0, g = 0.5;
  const pluss::Series nu = pluss::series::make({1.0, -1.0}, {2, 1});
  const auto propensity = [&](const pluss::Series &x) {
    const pluss::Series birth = x.mul(0.0).add(k);
    return birth.unite(std::vector<pluss::Series>{x.mul(g)}, -1);
  };
  const pluss::Series x0 = pluss::series::zeros({2000, 1}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  ssa::SsaOptions options;
  options.seed = 12345;
  const auto run = ssa::gillespie(propensity, nu, x0, 20.0, options);
  const double mean = run.state.mean().item<double>();
  const double var = run.state.sub(mean).square().mean().item<double>();
  out.writeln("completed: ", run.completed ? "yes" : "no");
  out.writeln("mean copies at t = 20: ", mean, " (stationary value k/g = ", k / g, ")");
  out.writeln("variance / mean: ", var / mean, " (Poisson: 1)");
  out.writeln("mean events per replicate: ", run.events.mean().item<double>());
}

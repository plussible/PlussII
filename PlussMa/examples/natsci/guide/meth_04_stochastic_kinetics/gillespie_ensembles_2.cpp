#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // stochastic SIR in a population of N = 200: infection S + I -> 2 I at rate beta S I / N, recovery I -> R at rate gamma I
  const double beta = 1.0, gamma = 0.5, n = 200.0;  // basic reproduction number beta / gamma = 2
  const pluss::Series nu = pluss::series::make({-1.0, 1.0, 0.0, 0.0, -1.0, 1.0}, {2, 3});
  const auto propensity = [&](const pluss::Series &x) {
    const pluss::Series s = x.select(-1, 0), i = x.select(-1, 1);
    return s.mul(i).mul(beta / n).unsqueeze(-1).unite(std::vector<pluss::Series>{i.mul(gamma).unsqueeze(-1)}, -1);
  };
  const std::int64_t replicates = 4000;
  std::vector<double> start;
  for (std::int64_t r = 0; r < replicates; ++r) start.insert(start.end(), {n - 1.0, 1.0, 0.0});
  const pluss::Series x0 = pluss::series::make(start, {replicates, 3}).to(pluss::ScalarType::Float64);

  common::ssa::SsaOptions options;
  options.seed = 7;
  const auto run = common::ssa::gillespie(propensity, nu, x0, 100.0, options);

  const pluss::Series recovered = run.state.select(-1, 2);
  const pluss::Series major = recovered.ge(20.0);
  const double major_fraction = major.to(pluss::ScalarType::Float64).mean().item<double>();
  const double major_mean = recovered.mul(major.to(pluss::ScalarType::Float64)).sum().item<double>() / major.to(pluss::ScalarType::Float64).sum().item<double>();
  // final-size equation z = 1 - exp(-R0 z) for the large-outbreak attack rate
  double z = 0.5;
  for (int i = 0; i < 200; ++i) z = 1.0 - std::exp(-(beta / gamma) * z);
  out.writeln("completed: ", run.completed ? "yes" : "no");
  out.writeln("fraction of runs with a large outbreak: ", major_fraction, " (branching theory: 1 - gamma/beta = ", 1.0 - gamma / beta, ")");
  out.writeln("mean final size of a large outbreak: ", major_mean, " (deterministic N z = ", n * z, ")");
  out.writeln("runs that fizzled out with fewer than 20 recovered: ", replicates - static_cast<std::int64_t>(major.to(pluss::ScalarType::Float64).sum().item<double>()));
}

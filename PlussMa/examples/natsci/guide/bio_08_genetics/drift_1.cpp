#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace genetics = biology::genetics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a population of N = 50 in which a mutant with relative fitness r replaces others one at a time (Moran process)
  const std::int64_t n = 50;
  const auto start = vec({1.0, 10.0, 25.0});
  for (double r : {1.0, 1.1, 1.5}) {
    const auto exact = genetics::absorption(genetics::moran_transition(n, r));
    out.writeln("r = ", r, ":  chance a lone mutant takes over = ", (exact.fixation).reshape({-1}).select(0, 1).item<double>(),
                ", closed form = ", (genetics::moran_fixation(r, n, vec({1.0}))).reshape({-1}).select(0, 0).item<double>());
  }
  const auto chain = genetics::absorption(genetics::moran_transition(n, 1.1));
  out.writeln("r = 1.1: takeover chance from 1, 10, 25 mutants = ", genetics::moran_fixation(1.1, n, start));
  out.writeln("r = 1.1: expected steps until one type is left, from 1, 10, 25 mutants = ",
              std::vector<double>{(chain.time).reshape({-1}).select(0, 1).item<double>(), (chain.time).reshape({-1}).select(0, 10).item<double>(), (chain.time).reshape({-1}).select(0, 25).item<double>()});

  // finite populations with random drift: Wright-Fisher, 200 replicate populations of 100 individuals
  const auto p0 = vec(std::vector<double>(200, 0.5));
  const auto run = genetics::simulate(p0, 100, genetics::additive(0.0), 2000, 7);
  const int fixed_a = static_cast<int>(run.frequency.ge(1.0).to(pluss::ScalarType::Float64).sum().item<double>());
  out.writeln("neutral drift from 50%: ", fixed_a, " of 200 populations ended with A fixed, after ", run.generations, " generations, all absorbed: ", run.absorbed ? "yes" : "no");
}

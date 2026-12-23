#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace inter = population::interaction;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // two competitors, dn_i = r_i n_i (1 - sum_j alpha_ij n_j / K_i), with K = 100 for both, started at 10 each
  const auto r = vec({1.0, 1.0}), k = vec({100.0, 100.0});
  const auto start = vec({10.0, 12.0});
  const auto run = [&](const char *label, const pluss::Series &alpha) {
    const auto rate = [&](const pluss::Series &n) { return inter::competitive_rate(n, r, k, alpha); };
    out.writeln(label, flat(dynamics::simulate(rate, start, 0.0, 60.0, 3000)));
  };
  run("weak competition  (alpha = 0.5): ", mat({{1.0, 0.5}, {0.5, 1.0}}));
  run("strong competition (alpha = 1.5): ", mat({{1.0, 1.5}, {1.5, 1.0}}));
  run("species 1 dominant (a12 = 0.4, a21 = 1.6): ", mat({{1.0, 0.4}, {1.6, 1.0}}));
}

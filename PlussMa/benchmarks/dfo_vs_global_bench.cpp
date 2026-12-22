// The derivative-free solvers of PlussMa (DFO: Nelder-Mead, pattern search, differential evolution, particle swarm) on
// bounded test functions, with the MATLAB fminsearch / patternsearch / ga / particleswarm rows produced by dfo_vs_global.m
// from starting points drawn the same way (uniform in the box; MATLAB uses its own stream). Prints one JSON object per (solver, case, seed):
//   {lib,case,seed,ms,objective,evals,ok}
//   dfo_vs_global_bench run
#include <pluss/pluss.h>
#include <pluss/subsp/math/optim.h>
#include <pluss/ma/math/optimization.h>

#include <chrono>
#include <cmath>
#include <iostream>
#include <random>

using pluss::Series;
using pluss::ScalarType;
namespace opt = pluss::subsp::math::optimization;

namespace {
constexpr std::int64_t kBudget = 20000;
constexpr int kSeeds = 5;
const double kPi = 3.14159265358979323846;

Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(ScalarType::Float64); }

struct Fn {
  std::string name; int n; double lo, hi;
  std::function<Series(const Series &)> f;     // Series form for the solver
  std::function<double(const std::vector<double> &)> d;  // plain form for reporting
};

std::vector<Fn> functions() {
  std::vector<Fn> v;
  auto add = [&](std::string name, int n, double lo, double hi, auto f, auto d) { v.push_back({name, n, lo, hi, f, d}); };
  for (int n : {2, 10}) {
    add("rastrigin_" + std::to_string(n), n, -5.12, 5.12,
        [n](const Series &x) { return (x.square() - 10.0 * (2.0 * kPi * x).cos()).sum() + 10.0 * n; },
        [n](const std::vector<double> &x) { double s = 10.0 * n; for (double a : x) s += a * a - 10 * std::cos(2 * kPi * a); return s; });
  }
  add("ackley_10", 10, -32.768, 32.768,
      [](const Series &x) { const double n = static_cast<double>(x.numel()); return -20.0 * ((x.square().sum() / n).sqrt() * -0.2).exp() - ((2.0 * kPi * x).cos().sum() / n).exp() + 20.0 + std::exp(1.0); },
      [](const std::vector<double> &x) { double a = 0, b = 0; for (double v : x) { a += v * v; b += std::cos(2 * kPi * v); } const double n = x.size(); return -20 * std::exp(-0.2 * std::sqrt(a / n)) - std::exp(b / n) + 20 + std::exp(1.0); });
  add("rosenbrock_10", 10, -5.0, 10.0,
      [](const Series &x) { const auto n = x.numel(); auto a = x.slice(0, 0, n - 1), b = x.slice(0, 1, n); return ((1.0 - a).square() + 100.0 * (b - a.square()).square()).sum(); },
      [](const std::vector<double> &x) { double s = 0; for (size_t i = 0; i + 1 < x.size(); ++i) s += std::pow(1 - x[i], 2) + 100 * std::pow(x[i + 1] - x[i] * x[i], 2); return s; });
  add("abs_sum_10", 10, -10.0, 10.0,   // non-smooth: |x_1 - 1| + sum |x_i - x_{i-1}|
      [](const Series &x) { const auto n = x.numel(); return (x.select(0, 0) - 1.0).abs() + (x.slice(0, 1, n) - x.slice(0, 0, n - 1)).abs().sum(); },
      [](const std::vector<double> &x) { double s = std::abs(x[0] - 1); for (size_t i = 1; i < x.size(); ++i) s += std::abs(x[i] - x[i - 1]); return s; });
  add("sphere_30", 30, -5.0, 5.0,
      [](const Series &x) { return x.square().sum(); },
      [](const std::vector<double> &x) { double s = 0; for (double a : x) s += a * a; return s; });
  return v;
}

std::vector<double> start_point(const Fn &f, int seed) {
  std::mt19937_64 g(900 + seed); std::uniform_real_distribution<double> u(f.lo, f.hi);
  std::vector<double> x(f.n); for (auto &a : x) a = u(g); return x;
}
void emit(const std::string &lib, const std::string &cs, int seed, double ms, double obj, std::int64_t ev, bool ok) {
  std::cout << "{\"lib\":\"" << lib << "\",\"case\":\"" << cs << "\",\"seed\":" << seed << ",\"ms\":" << ms << ",\"objective\":" << obj << ",\"evals\":" << ev << ",\"ok\":" << (ok ? 1 : 0) << "}\n";
}
} // namespace

int main(int, char **) {
  for (const auto &fn : functions()) {
    const std::int64_t pop = fn.n >= 30 ? 200 : 100;
    struct Entry { const char *label; opt::DfoSolverKind kind; };
    const Entry entries[] = {{"pluss DFO NelderMead", opt::DfoSolverKind::NelderMead}, {"pluss DFO PatternSearch", opt::DfoSolverKind::PatternSearch},
                             {"pluss DFO DifferentialEvolution", opt::DfoSolverKind::DifferentialEvolution}, {"pluss DFO ParticleSwarm", opt::DfoSolverKind::ParticleSwarm}};
    for (const auto &e : entries) {
      for (int seed = 1; seed <= kSeeds; ++seed) {
        opt::DfoProblem p; p.initial = vec(start_point(fn, seed)); p.objective = fn.f;
        p.lower_bounds = vec(std::vector<double>(fn.n, fn.lo)); p.upper_bounds = vec(std::vector<double>(fn.n, fn.hi));
        opt::DfoOptions o; o.solver = e.kind; o.max_evaluations = kBudget; o.max_iterations = 100000; o.rng_seed = 1000 + seed;
        o.differential_evolution.population_size = pop; o.differential_evolution.max_evaluations = kBudget; o.differential_evolution.max_generations = 100000;
        o.particle_swarm.population_size = pop; o.particle_swarm.max_evaluations = kBudget; o.particle_swarm.max_generations = 100000;
        o.differential_evolution.rng_seed = o.particle_swarm.rng_seed = 1000 + seed;
        const auto t0 = std::chrono::steady_clock::now();
        try {
          const auto r = opt::DFO::solve(p, o);
          const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
          const auto x = r.minimizer.to(ScalarType::Float64).items<double>();
          emit(e.label, fn.name, seed, ms, fn.d(x), r.diagnostics.evaluations, r.status == opt::DfoStatus::Converged);
        } catch (const pluss::Error &err) { std::cerr << fn.name << " " << e.label << ": " << err.message() << "\n"; }
      }
    }
  }
}

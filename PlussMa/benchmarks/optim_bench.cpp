// PlussMa solvers (linprog, milp, qp, roots, septima, optima) timed on problems written by optim_vs_scipy.py.
//
//   optim_bench <data directory> [case ...]
//
// One JSON object per line: {"lib":"pluss","case":"lp_200x400","ms":..,"objective":..,"iterations":..,"ok":1,"reps":..}.
// ms is the median over `reps` solves after one warm-up solve. The Python driver solves the same problems with
// scipy.optimize and reports the objective values side by side so a faster-but-wrong answer shows.
#include <pluss/ma.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <limits>
#include <string>
#include <vector>

namespace optim = pluss::subsp::math::optim;
namespace lp = pluss::subsp::math::linprog;
namespace milp = pluss::subsp::math::milp;
namespace qp = pluss::subsp::math::qp;
namespace roots = pluss::subsp::math::roots;
using pluss::Series;

namespace {

const auto f64 = pluss::ScalarType::Float64;
std::string dir;
std::vector<std::string> only;

std::vector<double> read(const std::string &name) {
  std::ifstream in(dir + "/" + name + ".f64", std::ios::binary | std::ios::ate);
  if (!in) { std::fprintf(stderr, "cannot open %s\n", name.c_str()); std::exit(2); }
  std::vector<double> v(static_cast<std::size_t>(in.tellg()) / sizeof(double));
  in.seekg(0);
  in.read(reinterpret_cast<char *>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(double)));
  return v;
}
Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(f64); }
Series mat(const std::vector<double> &v, std::int64_t r, std::int64_t c) { return pluss::make_series(v, {r, c}).to(f64); }

bool want(const std::string &n) { return only.empty() || std::find(only.begin(), only.end(), n) != only.end(); }

struct Outcome { double objective; double iterations; bool ok; };

void run(const std::string &name, int reps, const std::function<Outcome()> &solve) {
  if (!want(name)) return;
  Outcome last = solve(); // warm-up
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    const auto t0 = std::chrono::steady_clock::now();
    last = solve();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end());
  std::printf("{\"lib\":\"pluss\",\"case\":\"%s\",\"ms\":%.4f,\"objective\":%.10g,\"iterations\":%.0f,\"ok\":%d,\"reps\":%d}\n", name.c_str(),
              t[t.size() / 2], last.objective, last.iterations, last.ok ? 1 : 0, reps);
  std::fflush(stdout);
}

Series rosenbrock(const Series &x, std::int64_t n) {
  auto head = x.slice(0, 0, n - 1), tail = x.slice(0, 1, n);
  return ((tail - head.square()).square() * 100.0 + (1.0 - head).square()).sum();
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 2) { std::fprintf(stderr, "usage: optim_bench <data dir> [case ...]\n"); return 2; }
  dir = argv[1];
  only.assign(argv + 2, argv + argc);

  // Linear programs: minimize c.x subject to A x <= b, 0 <= x <= 10 (interior point is the default method).
  for (auto [m, n] : std::vector<std::pair<int, int>>{{50, 100}, {200, 400}, {500, 1000}}) {
    const std::string tag = std::to_string(m) + "x" + std::to_string(n);
    lp::Problem p;
    p.c = vec(read("lp_" + tag + "_c"));
    p.a_ub = mat(read("lp_" + tag + "_A"), m, n);
    p.b_ub = vec(read("lp_" + tag + "_b"));
    p.lower = vec(std::vector<double>(n, 0.0));
    p.upper = vec(std::vector<double>(n, 10.0));
    for (auto method : {lp::Method::InteriorPoint, lp::Method::Simplex}) {
      lp::Options o;
      o.method = method;
      run(std::string(method == lp::Method::InteriorPoint ? "lp_ipm_" : "lp_simplex_") + tag, m >= 500 ? 3 : 7, [&] {
        const auto r = lp::solve(p, o);
        return Outcome{r.objective.item<double>(), static_cast<double>(r.iterations), lp::success(static_cast<lp::Status>(static_cast<int>(r.status.item<double>())))};
      });
    }
  }

  // Mixed-integer programs: 0/1 knapsack.
  for (int n : {24, 40}) {
    const std::string tag = std::to_string(n);
    milp::Problem p;
    p.lp.c = vec(read("milp_" + tag + "_c"));
    p.lp.a_ub = mat(read("milp_" + tag + "_a"), 1, n);
    p.lp.b_ub = vec(read("milp_" + tag + "_b"));
    p.lp.lower = vec(std::vector<double>(n, 0.0));
    p.lp.upper = vec(std::vector<double>(n, 1.0));
    p.integer = vec(std::vector<double>(n, 1.0));
    run("milp_knapsack_" + tag, 5, [&] {
      const auto r = milp::solve(p);
      return Outcome{r.objective.item<double>(), static_cast<double>(r.nodes), r.status == milp::Status::Optimal};
    });
  }

  // Convex quadratic programs: 0.5 x'Px + q'x.
  for (int n : {50, 200}) {
    const std::string tag = std::to_string(n);
    const auto P = mat(read("qp_" + tag + "_P"), n, n);
    const auto q = vec(read("qp_" + tag + "_q"));
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<double> eye(static_cast<std::size_t>(n) * n, 0.0);
    for (int i = 0; i < n; ++i) eye[static_cast<std::size_t>(i) * n + i] = 1.0;
    // box: -1 <= x <= 1
    run("qp_box_" + tag, n >= 200 ? 5 : 15, [&] {
      const auto r = qp::solve(P, q, mat(eye, n, n), vec(std::vector<double>(n, -1.0)), vec(std::vector<double>(n, 1.0)));
      return Outcome{r.objective.item<double>(), static_cast<double>(r.iterations), r.converged};
    });
    // simplex: sum x = 1, x >= 0
    std::vector<double> a = std::vector<double>(static_cast<std::size_t>(n), 1.0);
    a.insert(a.end(), eye.begin(), eye.end());
    std::vector<double> lo(static_cast<std::size_t>(n) + 1, 0.0), hi(static_cast<std::size_t>(n) + 1, inf);
    lo[0] = 1.0; hi[0] = 1.0;
    run("qp_simplex_" + tag, n >= 200 ? 5 : 15, [&] {
      const auto r = qp::solve(P, q, mat(a, n + 1, n), vec(lo), vec(hi));
      return Outcome{r.objective.item<double>(), static_cast<double>(r.iterations), r.converged};
    });
    // the same simplex problem with tolerances of 1e-9: the defaults (1e-5) leave the constraints violated by about 1e-4
    qp::Options tight;
    tight.abs_tol = 1e-9; tight.rel_tol = 1e-9; tight.max_iters = 20000;
    run("qp_simplex_" + tag + "_tight", n >= 200 ? 5 : 15, [&] {
      const auto r = qp::solve(P, q, mat(a, n + 1, n), vec(lo), vec(hi), tight);
      return Outcome{r.objective.item<double>(), static_cast<double>(r.iterations), r.converged};
    });
  }

  // Root finding: x^3 - x - k = 0 for many values of k at once (pluss solves all lanes together).
  for (int lanes : {1, 1000, 100000}) {
    std::vector<double> kv(static_cast<std::size_t>(lanes));
    for (int i = 0; i < lanes; ++i) kv[static_cast<std::size_t>(i)] = 0.5 + 500.0 * i / std::max(1, lanes - 1);
    const Series k = vec(kv);
    const roots::Fn f = [&](const Series &x) { return x.pow(3.0) - x - k; };
    const roots::Fn df = [&](const Series &x) { return x.square() * 3.0 - 1.0; };
    const Series lo = k * 0.0 + 1.0, hi = k * 0.0 + 10.0, start = k * 0.0 + 5.0;
    const std::string tag = std::to_string(lanes);
    auto check = [&](const roots::Result &r) { return Outcome{r.residual.abs().max().item<double>(), static_cast<double>(r.iterations), true}; };
    run("roots_illinois_" + tag, lanes >= 100000 ? 5 : 20, [&] { return check(roots::illinois(f, lo, hi, {200, 1e-12, 0.0, 8})); });
    run("roots_newton_" + tag, lanes >= 100000 ? 5 : 20, [&] { return check(roots::newton(f, start, df, {100, 1e-12, 0.0, 8})); });
  }

  // Unconstrained smooth minimization: Rosenbrock, exact gradients from the Series tape.
  for (int n : {10, 100}) {
    std::vector<double> s0(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) s0[static_cast<std::size_t>(i)] = (i % 2 == 0) ? -1.2 : 1.0;
    const Series start = vec(s0);
    auto obj = [n](const Series &x) { return rosenbrock(x, n); };
    run("rosenbrock_septima_lbfgs_" + std::to_string(n), 7, [&] {
      optim::SeptimaSolveOptions o;
      o.step.optimizer = optim::SeptimaOptimizer::Lbfgs;
      o.max_iterations = 2000;
      const auto r = optim::septima(obj, start, o);
      return Outcome{r.objective_value, static_cast<double>(r.function_evaluations), r.converged};
    });
    run("rosenbrock_optima_" + std::to_string(n), 5, [&] {
      const auto r = optim::optima(obj, start);
      return Outcome{r.evaluation.value.item<double>(), static_cast<double>(r.iteration), r.converged};
    });
  }

  // Nonlinear inequality: closest point of the unit ball to (1, 2, ..., 10)/10 scaled outside the ball.
  {
    const int n = 10;
    std::vector<double> t(n);
    for (int i = 0; i < n; ++i) t[static_cast<std::size_t>(i)] = (i + 1) / 5.0;
    const Series target = vec(t);
    auto obj = [&](const Series &x) { return (x - target).square().sum(); };
    const auto ball = optim::constraints().nl_ineq([](const optim::ParameterPack<Series> &p) { return p.at("x").square().sum() - 1.0; });
    run("ball_constrained_10_optima", 7, [&] {
      const auto r = optim::optima(obj, vec(std::vector<double>(n, 0.0)), {}, ball);
      return Outcome{r.evaluation.value.item<double>(), static_cast<double>(r.iteration), r.converged};
    });
  }
  return 0;
}

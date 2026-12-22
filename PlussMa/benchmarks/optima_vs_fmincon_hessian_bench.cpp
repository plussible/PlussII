// Optima on five Hock-Schittkowski problems with a quasi-Newton curvature (Bfgs) and with the exact curvature (Exact), for
// SequentialQP and InternalProtocol. The MATLAB side is optima_vs_fmincon_hessian.m. One JSON object per line.
#include <pluss/ma.h>
#include <pluss/subsp/math/optim_fwd.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;
namespace {
Pack pk(const std::vector<std::pair<std::string, double>> &b) {
  std::vector<Pack::Block> out;
  for (const auto &[n, v] : b) out.push_back({n, pluss::make_series(v).to(pluss::ScalarType::Float64).reshape({1})});
  return Pack(out);
}
void solve(const std::string &cs, const optim::ConstrainedProblem &p, const Pack &x0) {
  for (auto alg : {optim::OptimaAlgorithm::SequentialQP, optim::OptimaAlgorithm::InternalProtocol}) {
    for (auto hess : {optim::OptimaHessianApproximation::Bfgs, optim::OptimaHessianApproximation::Exact}) {
      optim::OptimaOptions o;
      o.algorithm = alg;
      o.sequential_qp.max_iterations = 1000; o.sequential_qp.constraint_tolerance = 1e-8; o.sequential_qp.optimality_tolerance = 1e-6;
      o.sequential_qp.hessian_approximation = hess;
      o.internal_protocol.max_iterations = 1000; o.internal_protocol.constraint_tolerance = 1e-8; o.internal_protocol.optimality_tolerance = 1e-6;
      o.internal_protocol.hessian_approximation = hess;
      std::vector<double> t; optim::OptimaState r;
      for (int k = 0; k <= 3; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        r = optim::optima(p, x0, o);
        const auto t1 = std::chrono::steady_clock::now();
        if (k > 0) t.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
      }
      std::sort(t.begin(), t.end());
      std::printf("{\"lib\":\"pluss optima %s (%s curvature)\",\"case\":\"%s\",\"ms\":%.5f,\"objective\":%.10g,\"iterations\":%lld,\"evals\":%lld,\"ok\":%d,\"viol\":%.3g}\n",
                  alg == optim::OptimaAlgorithm::SequentialQP ? "SequentialQP" : "InternalProtocol",
                  hess == optim::OptimaHessianApproximation::Bfgs ? "quasi-Newton" : "exact", cs.c_str(), t[1], r.evaluation.value.item<double>(),
                  (long long)r.iteration, (long long)r.function_evaluations, r.exit_flag == optim::OptimaExitFlag::Converged ? 1 : 0,
                  r.evaluation.max_constraint_violation);
    }
  }
}
} // namespace
int main() {
  auto hs = [&](const char *name, optim::ConstrainedProblem p, const Pack &x0) { solve(name, p, x0); };
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { return (1.0 - q.at("x1")).square(); };
      p.nonlinear.equality = [](const Pack &q) { return 10.0 * (q.at("x2") - q.at("x1").square()); };
      hs("hs_6", p, pk({{"x1", -1.2}, {"x2", 1}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { auto x1 = q.at("x1"), x2 = q.at("x2"); return 0.5 * x1 * x1 + x2 * x2 - x1 * x2 - 7.0 * x1 - 7.0 * x2; };
      p.nonlinear.inequality = [](const Pack &q) { return 4.0 * q.at("x1").square() + q.at("x2").square() - 25.0; };
      hs("hs_12", p, pk({{"x1", 0}, {"x2", 0}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { return 0.01 * q.at("x1").square() + q.at("x2").square() - 100.0; };
      p.nonlinear.inequality = [](const Pack &q) { return 10.0 - 10.0 * q.at("x1") + q.at("x2"); };
      p.bounds.lower = pk({{"x1", 2}, {"x2", -50}}); p.bounds.upper = pk({{"x1", 50}, {"x2", 50}});
      hs("hs_21", p, pk({{"x1", -1}, {"x2", -1}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { return (q.at("x1") - q.at("x2")).square() + (q.at("x2") - q.at("x3")).pow(4.0); };
      p.nonlinear.equality = [](const Pack &q) { return q.at("x1") * (1.0 + q.at("x2").square()) + q.at("x3").pow(4.0) - 3.0; };
      hs("hs_26", p, pk({{"x1", -2.6}, {"x2", 2}, {"x3", 2}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { auto x1 = q.at("x1"), x2 = q.at("x2"), x3 = q.at("x3"); return 9.0 - 8.0 * x1 - 6.0 * x2 - 4.0 * x3 + 2.0 * x1 * x1 + 2.0 * x2 * x2 + x3 * x3 + 2.0 * x1 * x2 + 2.0 * x1 * x3; };
      p.nonlinear.inequality = [](const Pack &q) { return q.at("x1") + q.at("x2") + 2.0 * q.at("x3") - 3.0; };
      p.bounds.lower = pk({{"x1", 0}, {"x2", 0}, {"x3", 0}});
      hs("hs_35", p, pk({{"x1", 0.5}, {"x2", 0.5}, {"x3", 0.5}})); }
}

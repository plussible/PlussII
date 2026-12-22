#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <functional>

namespace quantum = pluss::subsp::natsci::physics::quantum;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto R = [](const pluss::Series &re) { return pluss::series::complex(re, pluss::series::zeros_like(re)); };
  const auto vec = [](const std::vector<double> &v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto rows = pluss::series::make(std::vector<std::int64_t>{0, 1, 1, 2, 2, 3, 3, 4, 4, 5});
  const auto cols = pluss::series::make(std::vector<std::int64_t>{1, 0, 2, 1, 3, 2, 4, 3, 5, 4});
  const auto h = quantum::sparse_op(6, rows, cols, R(pluss::series::full({10}, 1.0, pluss::ScalarType::Float64)), {}, true);
  const auto site0 = quantum::ket(R(pluss::series::make({1.0, 0.0, 0.0, 0.0, 0.0, 0.0})));
  const auto times = vec({0.0, 2.0});
  quantum::SolveOptions krylov;
  krylov.method = quantum::SolveMethod::Krylov;
  quantum::SolveOptions adaptive;
  adaptive.method = quantum::SolveMethod::RK45;
  adaptive.relative_tolerance = 1e-10;
  adaptive.absolute_tolerance = 1e-12;
  const auto a = quantum::schrod(h, site0, times, krylov);
  const auto b = quantum::schrod(h, site0, times, adaptive);
  out.writeln("largest difference between the Krylov and the adaptive Runge-Kutta amplitudes =", flat(a.value().sub(b.value()).abs().amax())[0]);
}

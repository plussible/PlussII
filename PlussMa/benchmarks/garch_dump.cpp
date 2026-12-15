// Writes the simulated GARCH(1,1) returns used by optima_clone_parity_bench (same truth, sizes and seeds) as raw float64
// files garch_<n>.f64 so MATLAB and scipy solve the identical likelihood.   garch_dump <output directory>
#include <pluss/ma.h>

#include <cstdio>
#include <fstream>
#include <string>

int main(int argc, char **argv) {
  if (argc < 2) return 2;
  const auto cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const struct { std::int64_t n; std::uint64_t seed; } tiers[] = {{40, 20260225ULL}, {200, 20260235ULL}, {800, 20260245ULL}};
  for (const auto &t : tiers) {
    const auto z = pluss::series::randn({t.n}, cfg, t.seed).items<double>();
    std::vector<double> r(static_cast<std::size_t>(t.n));
    const double omega = 0.02, alpha = 0.08, beta = 0.90;
    double var = omega / std::max(1.0 - alpha - beta, 1e-8);
    for (std::size_t i = 0; i < r.size(); ++i) {
      r[i] = std::sqrt(std::max(var, 1e-12)) * z[i];
      var = omega + alpha * r[i] * r[i] + beta * var;
    }
    std::ofstream(std::string(argv[1]) + "/garch_" + std::to_string(t.n) + ".f64", std::ios::binary).write(reinterpret_cast<const char *>(r.data()), static_cast<std::streamsize>(r.size() * 8));
  }
}

// Runs every Series linear algebra method with its input on the GPU, with nothing allowed back to the CPU, and compares
// the answer with the CPU's.
#include <pluss/core.h>

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

using pluss::ScalarType;
using pluss::Series;

namespace {

// Lifts PLUSS_CUDA_FORBID_CPU_MATERIALIZATION while it lives.
struct ReadBack {
  static constexpr const char* kName = "PLUSS_CUDA_FORBID_CPU_MATERIALIZATION";
  const char* held = std::getenv(kName);
  const std::string value = held ? held : "";
  ReadBack() { unsetenv(kName); }
  ~ReadBack() { if (!value.empty()) setenv(kName, value.c_str(), 1); }
};

std::string clean(std::string s) {
  for (char& c : s) if (c == '\n') c = ' ';
  return s.substr(0, 140);
}

using Op = std::function<Series(const Series&, const Series&)>;

void run(const std::string& name, const Op& op, const Series& a, const Series& b, pluss::Platform gpu) {
  std::cout << name << " | ";
  try {
    const Series expected = op(a, b);
    const Series on_a = a.to(gpu), on_b = b.to(gpu);
    const Series out = op(on_a, on_b);
    const ReadBack reading;
    const bool stayed = out.platform() == gpu;
    const Series got = out.to(pluss::pCPU).to(expected.scalar_type());
    const double scale = std::max(1.0, expected.abs().max().to(ScalarType::Float64).item<double>());
    const double gap = (got - expected).abs().max().to(ScalarType::Float64).item<double>() / scale;
    std::cout << (stayed ? "gpu" : "CPU-RESULT") << " | gap " << gap;
  } catch (const pluss::Error& e) {
    std::cout << "FAIL " << clean(e.message());
  } catch (const std::exception& e) {
    std::cout << "FAIL " << clean(e.what());
  }
  std::cout << std::endl;
}

}  // namespace

int main(int argc, char** argv) {
  const std::string device = argc > 1 ? argv[1] : "cuda";
  const pluss::Platform gpu = device == "mps" ? pluss::pMPS : pluss::Platform::CUDA;
  // The same op on the symmetric matrices of a decomposition, so that signs do not enter the comparison.
  const std::vector<std::pair<std::string, Op>> ops = {
      {"matmul", [](const Series& a, const Series& b) { return a.linearalg().matmul(b); }},
      {"mv", [](const Series& a, const Series& b) { return a.linearalg().mv(b.select(1, 0)); }},
      {"tensordot", [](const Series& a, const Series& b) { return a.tensordot(b, 1); }},
      {"norm", [](const Series& a, const Series&) { return a.norm(); }},
      {"det", [](const Series& a, const Series&) { return a.linearalg().det(); }},
      {"logdet", [](const Series& a, const Series&) { return a.linearalg().logdet(); }},
      {"slogdet", [](const Series& a, const Series&) { return a.linearalg().slogdet(); }},
      {"inverse", [](const Series& a, const Series&) { return a.linearalg().inverse(); }},
      {"cholesky", [](const Series& a, const Series&) { return a.linearalg().cholesky(); }},
      {"cholesky_inverse", [](const Series& a, const Series&) { return a.linearalg().cholesky().linearalg().cholesky_inverse(); }},
      {"cholesky_solve", [](const Series& a, const Series& b) { return a.linearalg().cholesky().linearalg().cholesky_solve(b); }},
      {"triangular_solve", [](const Series& a, const Series& b) { return a.linearalg().triangular_solve(b, true, false); }},
      {"lu_solve", [](const Series& a, const Series& b) { return a.linearalg().lu_solve(b); }},
      {"qr_q", [](const Series& a, const Series&) { return a.linearalg().qr_q().abs(); }},
      {"qr_r", [](const Series& a, const Series&) { return a.linearalg().qr_r().abs(); }},
      {"svd_s", [](const Series& a, const Series&) { return a.linearalg().svd_s(); }},
      {"svd_u", [](const Series& a, const Series&) { return a.linearalg().svd_u().abs(); }},
      {"svd_vh", [](const Series& a, const Series&) { return a.linearalg().svd_vh().abs(); }},
      {"eigvalsh", [](const Series& a, const Series&) { return a.linearalg().eigvalsh(); }},
      {"eigh_vectors", [](const Series& a, const Series&) { return a.linearalg().eigh().vectors.abs(); }},
      {"pinverse", [](const Series& a, const Series&) { return a.linearalg().pinverse(); }},
      {"matrix_power", [](const Series& a, const Series&) { return a.linearalg().matrix_power(3); }},
      {"matrix_exp", [](const Series& a, const Series&) { return (a * 0.05).linearalg().matrix_exp(); }},
  };
  constexpr std::int64_t n = 6;
  const Series raw = pluss::series::randn({n, n}, ScalarType::Float64, 3);
  // symmetric positive definite, well conditioned
  const Series spd = raw.matmul(raw.transpose(0, 1)) +
                     pluss::series::linspace(1.0, 6.0, n, ScalarType::Float64).diag_embed() * 4.0;
  const Series rhs = pluss::series::randn({n, 3}, ScalarType::Float64, 5);

  struct Variant {
    std::string name;
    Series a, b;
  };
  std::vector<Variant> variants = {
      {"float32", spd.to(ScalarType::Float32), rhs.to(ScalarType::Float32)},
      {"batch", spd.unsqueeze(0).unite({(spd * 1.5).unsqueeze(0)}, 0, true).to(ScalarType::Float32),
       rhs.unsqueeze(0).unite({(rhs * 0.5).unsqueeze(0)}, 0, true).to(ScalarType::Float32)},
      {"complex64", spd.to(ScalarType::Complex64), rhs.to(ScalarType::Complex64)},
  };
  if (device != "mps") variants.push_back({"float64", spd, rhs});
  for (const auto& v : variants) {
    for (const auto& [name, op] : ops) {
      // mv and tensordot are defined for single matrices, not for a stack of them.
      if (v.name == "batch" && (name == "mv" || name == "tensordot")) continue;
      run(v.name + " " + name, op, v.a, v.b, gpu);
    }
  }
}

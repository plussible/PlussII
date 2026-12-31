#include <pluss/codem/cpu_diagnostics.h>
#include <pluss/subsp/math/linalg_lapack.h>
#include "CodeM/native/cpu/BlasGemm.h"
#include "CodeM/native/cpu/TypedArithmetic.h"
#include "CodeM/native/cpu/VectorMath.h"
#include "MSharp/CpuBudget.h"

#include <array>
#include <cstdlib>
#include <sstream>

namespace pluss::codem {
namespace {
using namespace native::cpu;

void features(std::ostream& out, dispatch::Features cpu) {
  if (cpu.neon) out << " neon";
  if (cpu.avx2) out << " avx2";
  if (cpu.avx512f) out << " avx512f";
  if (cpu.avx512bw) out << " avx512bw";
  if (cpu.f16c) out << " f16c";
  if (!(cpu.neon || cpu.avx2 || cpu.avx512f || cpu.f16c)) out << " none detected";
}

const char* half_route(dispatch::Binary<Float16> fn) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
  if (fn == typed::half_span<typed::Op::Add>) return "f16c";
#elif defined(__aarch64__) && defined(__ARM_NEON)
  if (fn == typed::half_span<typed::Op::Add>) return "neon";
#endif
  return "portable conversion";
}

template<class T>
bool check_add(dispatch::Binary<T> fn) {
  std::array<T,67> x{}, y{}, z{};
  for (unsigned i=0; i<x.size(); ++i) {
    x[i] = T(i);
    y[i] = T(2*i+1);
  }
  fn(x.data(),y.data(),z.data(),x.size());
  for (unsigned i=0; i<x.size(); ++i)
    if (z[i] != T(3*i+1)) return false;
  return true;
}
} // namespace

CpuDiagnostics cpu_diagnostics() {
  using namespace native::cpu;
  const auto& table = dispatch::arithmetic();
  const auto built = dispatch::arithmetic_variants();
  std::ostringstream out;
  out << "\nSeries CPU acceleration\n  Usable SIMD      ";
  features(out, dispatch::capabilities());
  out << "\n  Built arithmetic  baseline";
  if (built.built.neon) out << " neon";
  if (built.built.avx2) out << " avx2";
  if (built.built.avx512f) out << " avx512";
  if (built.accelerate) out << " accelerate";
  out << "\n  Dispatch request  " << table.requested << '\n';
  if (table.selected.rejected)
    out << "  [warn] PLUSS_CPU_DISPATCH "
        << (table.requested == "unknown" ? "is unrecognized" : "is unavailable on this CPU or build")
        << ". Using baseline. Unset it to restore automatic selection.\n";
  else if (table.selected.route == dispatch::Route::Baseline)
    out << (table.requested == "baseline" ? "  Baseline forced by PLUSS_CPU_DISPATCH.\n"
                                        : "  [warn] No compatible accelerated arithmetic variant.\n");

  bool passed = true;
  auto record = [&](const char* label, const char* route, bool ok) {
    passed &= ok;
    out << "  " << label << route << (ok ? " [ok]\n" : " [FAIL]\n");
  };
  const auto route = dispatch::name(table.selected.route);
  record("FP32 add          ",route,check_add(table.f32.add));
  record("FP64 add          ",route,check_add(table.f64.add));
  auto half = typed::select<Float16,typed::Op::Add>();
  std::array<Float16,67> a{}, b{}, c{};
  a.fill(float16_from_float(1.5f));
  b.fill(float16_from_float(-0.5f));
  half(a.data(),b.data(),c.data(),a.size());
  bool ok = true;
  for (auto value : c) ok &= value.x == 0x3c00;
  record("FP16 add          ",half_route(half),ok);

  std::array<float,67> x{}, y{};
  for (unsigned i=0; i<x.size(); ++i) x[i] = float(i)/64 - 0.5f;
  const auto math = math_span::apply_with_route<math_span::Op::exp>(x.data(),y.data(),x.size());
  ok = true;
  for (unsigned i=0; i<x.size(); ++i)
    ok &= std::abs(y[i]-std::exp(double(x[i]))) <= 5e-7;
  record("FP32 exp          ",dispatch::name(math),ok);
  if (math == dispatch::Route::Baseline && table.selected.route != dispatch::Route::Baseline)
    out << (std::fegetround()!=FE_TONEAREST ? "  Vector math requires rounding to nearest.\n"
                                           : "  No compatible vector math kernel for this route.\n");

  const auto& budget = msharp::cpu_budget();
  out << "  MSharp CPU budget " << budget.workers() << " (hardware " << budget.hardware;
  if (budget.affinity) out << ", affinity " << budget.affinity;
  if (budget.quota) out << ", quota " << budget.quota;
  if (budget.requested) out << ", PLUSS_NUM_THREADS " << budget.requested;
  out << ")\n  BLAS provider     ";
  blas::print_runtime(out);
  if (!blas::available()) out << "  [warn] No linked BLAS provider. Using portable CPU routines.\n";
  if (blas::provider() == blas::Provider::OpenBLAS) {
    if (blas::openblas_threads() > static_cast<int>(budget.workers()))
      out << "  [warn] OpenBLAS thread count exceeds the MSharp CPU budget. Check thread overrides.\n";
    for (const char* key : {"OPENBLAS_NUM_THREADS","GOTO_NUM_THREADS","OMP_NUM_THREADS","OPENBLAS_CORETYPE"})
      if (std::getenv(key)) out << "  " << key << " is set.\n";
  }
  out << "  LAPACK            " << (PLUSS_LINALG_LAPACK ? "enabled" : "portable solvers") << '\n';
  return {out.str(),passed};
}
} // namespace pluss::codem

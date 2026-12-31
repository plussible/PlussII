// Runs the BLAS and LAPACK calls Series uses, in double and single precision, and says which one stopped and where. Built by the
// dependency pack's own checks, so a kernel that fails on a CPU generation is found before a pack is published.
#include <windows.h>
#include <immintrin.h>
#include <intrin.h>
#include <cblas.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" void dgesv_(const int*, const int*, double*, const int*, int*, double*, const int*, int*);

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
  const EXCEPTION_RECORD* r = e->ExceptionRecord;
  switch (r->ExceptionCode) {  // only the faults that end a program; C++ exceptions and debugger events pass
    case EXCEPTION_ACCESS_VIOLATION: case EXCEPTION_ILLEGAL_INSTRUCTION: case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_STACK_OVERFLOW: case EXCEPTION_INT_DIVIDE_BY_ZERO: case EXCEPTION_IN_PAGE_ERROR: case EXCEPTION_DATATYPE_MISALIGNMENT: break;
    default: return EXCEPTION_CONTINUE_SEARCH;
  }
  const auto* rip = reinterpret_cast<const unsigned char*>(e->ContextRecord->Rip);
  const auto* base = reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
  std::printf("EXCEPTION code=0x%08lX rip_rva=0x%llX imagebase=%p rsp_mod16=%llu\n", static_cast<unsigned long>(r->ExceptionCode),
              static_cast<unsigned long long>(rip - base), static_cast<const void*>(base),
              static_cast<unsigned long long>(e->ContextRecord->Rsp & 15));
  if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
    std::printf("  access violation: kind=%llu address=0x%llX\n", static_cast<unsigned long long>(r->ExceptionInformation[0]),
                static_cast<unsigned long long>(r->ExceptionInformation[1]));
  std::printf("  bytes at rip:");
  for (int i = 0; i < 16; ++i) std::printf(" %02X", rip[i]);
  std::printf("\n");
  std::fflush(stdout);
  TerminateProcess(GetCurrentProcess(), 3);
  return EXCEPTION_CONTINUE_SEARCH;
}

// .CRT$XCT runs before .CRT$XCU, where the library's start-up code (its CPU detection) is registered
static void early_install() { AddVectoredExceptionHandler(1, report); }
#pragma section(".CRT$XCT", read)
__declspec(allocate(".CRT$XCT")) static void (*early_hook)() = early_install;

static void cpu_line() {
  int regs[4];
  char brand[49] = {};
  for (int i = 0; i < 3; ++i) {
    __cpuid(regs, static_cast<int>(0x80000002 + i));
    std::memcpy(brand + 16 * i, regs, 16);
  }
  __cpuid(regs, 1);
  const bool osxsave = (regs[2] >> 27) & 1;
  unsigned long long xcr0 = osxsave ? _xgetbv(0) : 0;
  std::printf("cpu: %s | family/model/stepping from leaf 1 eax=0x%08X | XCR0=0x%llX\n", brand, static_cast<unsigned>(regs[0]), xcr0);
}

#define STEP(text) do { std::printf("case: %s\n", text); std::fflush(stdout); } while (0)

template <class T> struct Gemm;
template <> struct Gemm<double> {
  static void run(int n, const double* a, const double* b, double* c) {
    cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, n, n, n, 1.0, a, n, b, n, 0.0, c, n);
  }
};
template <> struct Gemm<float> {
  static void run(int n, const float* a, const float* b, float* c) {
    cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, n, n, n, 1.f, a, n, b, n, 0.f, c, n);
  }
};

template <class T> static bool product(const char* name, int n) {
  char text[64];
  std::snprintf(text, sizeof text, "%s %d x %d", name, n, n);
  STEP(text);
  std::vector<T> a(static_cast<size_t>(n) * n, T(1)), b(a), c(a.size(), T(0));
  Gemm<T>::run(n, a.data(), b.data(), c.data());
  if (c.front() != T(n) || c.back() != T(n)) {
    std::printf("  wrong product: %g and %g, wanted %d\n", static_cast<double>(c.front()), static_cast<double>(c.back()), n);
    return false;
  }
  return true;
}

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::puts("main reached");
  cpu_line();
  std::printf("config: %s\ncore: %s\n", openblas_get_config(), openblas_get_corename());
  bool ok = true;
  STEP("ddot 100000");
  {
    std::vector<double> x(100000, 2.0), y(100000, 3.0);
    if (cblas_ddot(100000, x.data(), 1, y.data(), 1) != 600000.0) { std::puts("  wrong dot"); ok = false; }
  }
  STEP("daxpy 100000");
  {
    std::vector<double> x(100000, 2.0), y(100000, 3.0);
    cblas_daxpy(100000, 2.0, x.data(), 1, y.data(), 1);
    if (y[0] != 7.0 || y.back() != 7.0) { std::puts("  wrong axpy"); ok = false; }
  }
  STEP("dgemv 1000 x 1000");
  {
    std::vector<double> a(1000 * 1000, 1.0), x(1000, 1.0), y(1000, 0.0);
    cblas_dgemv(CblasRowMajor, CblasNoTrans, 1000, 1000, 1.0, a.data(), 1000, x.data(), 1, 0.0, y.data(), 1);
    if (y[0] != 1000.0) { std::puts("  wrong gemv"); ok = false; }
  }
  for (int n : {2, 4, 8, 16, 33, 64, 128, 256, 512, 1000, 1024}) ok = product<double>("dgemm", n) && ok;
  for (int n : {16, 256, 1000}) ok = product<float>("sgemm", n) && ok;
  STEP("dsyrk 512");
  {
    std::vector<double> a(512 * 512, 1.0), c(512 * 512, 0.0);
    cblas_dsyrk(CblasRowMajor, CblasUpper, CblasNoTrans, 512, 512, 1.0, a.data(), 512, 0.0, c.data(), 512);
    if (c[0] != 512.0) { std::puts("  wrong syrk"); ok = false; }
  }
  STEP("dtrsm 256");
  {
    std::vector<double> a(256 * 256, 0.0), b(256 * 256, 1.0);
    for (int i = 0; i < 256; ++i) a[static_cast<size_t>(i) * 256 + i] = 2.0;
    cblas_dtrsm(CblasRowMajor, CblasLeft, CblasUpper, CblasNoTrans, CblasNonUnit, 256, 256, 1.0, a.data(), 256, b.data(), 256);
    if (b[0] != 0.5) { std::puts("  wrong trsm"); ok = false; }
  }
  STEP("dgesv 300");
  {
    const int n = 300, one = 1;
    std::vector<double> a(static_cast<size_t>(n) * n, 0.0), rhs(n, 4.0);
    std::vector<int> pivots(n);
    int info = 0, size = n;
    for (int i = 0; i < n; ++i) a[static_cast<size_t>(i) * n + i] = 2.0;
    dgesv_(&size, &one, a.data(), &size, pivots.data(), rhs.data(), &size, &info);
    if (info != 0 || rhs[0] != 2.0) { std::puts("  wrong solve"); ok = false; }
  }
  std::puts(ok ? "all cases passed" : "some case gave a wrong result");
  return ok ? 0 : 1;
}

// Times Series linearalg calls on float64 square matrices; one JSON line per call.
#include <pluss/pluss.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <vector>
static volatile double sink = 0;
static double med(int reps, const std::function<void()>& f) {
  for (int i = 0; i < 3; ++i) f();
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    auto t0 = std::chrono::steady_clock::now(); f();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end()); return t[t.size() / 2];
}
// Reads one byte of the result so the call cannot be dropped; the numpy and torch timings do not reduce their results either.
static void touch(const pluss::Series& s) { sink = sink + *static_cast<const volatile unsigned char*>(static_cast<const void*>(s.raw_data())); }
int main() {
  for (long long n : {128LL, 512LL, 1024LL}) {
    auto a = pluss::series::randn({n, n}, pluss::ScalarType::Float64, 1);
    auto b = pluss::series::randn({n, n}, pluss::ScalarType::Float64, 2);
    auto spd = a.matmul(a.transpose(0, 1)).add(pluss::series::eye(n, pluss::ScalarType::Float64).mul(double(n)));
    auto emit = [&](const char* op, int reps, const std::function<void()>& f) {
      try { std::printf("{\"op\":\"%s\",\"n\":%lld,\"ms\":%.6f}\n", op, n, med(reps, f)); }
      catch (const pluss::Error& e) { std::printf("{\"op\":\"%s\",\"n\":%lld,\"error\":\"%s\"}\n", op, n, e.message().c_str()); }
      std::fflush(stdout);
    };
    int r = n <= 128 ? 30 : (n <= 512 ? 11 : 7);
    emit("matmul", r, [&] { touch(a.matmul(b)); });
    emit("inverse", r, [&] { touch(a.linearalg.inverse()); });
    emit("det", r, [&] { touch(a.linearalg.det()); });
    emit("cholesky", r, [&] { touch(spd.linearalg.cholesky()); });
    emit("lu_solve", r, [&] { touch(a.linearalg.lu_solve(b)); });
    emit("qr_r", r, [&] { touch(a.linearalg.qr_r()); });
    emit("svd_s", n >= 1024 ? 3 : r, [&] { touch(a.linearalg.svd_s()); });
    emit("eigvalsh", n >= 1024 ? 3 : r, [&] { touch(spd.linearalg.eigvalsh()); });
    emit("svd_u", n >= 1024 ? 3 : r, [&] { touch(a.linearalg.svd_u(false)); });
    emit("eigh", n >= 1024 ? 3 : r, [&] { touch(spd.linearalg.eigh().vectors); });
  }
}

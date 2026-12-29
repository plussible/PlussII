// Times Series linearalg calls on float64 square matrices; one JSON line per call.
#include <pluss/pluss.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <vector>
static volatile double sink = 0;
static double med(int reps, const std::function<void()>& f) {
  f();
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    auto t0 = std::chrono::steady_clock::now(); f();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end()); return t[t.size() / 2];
}
static void touch(const pluss::Series& s) { sink = sink + s.sum().template item<double>(); }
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
    int r = n <= 128 ? 20 : (n <= 512 ? 5 : 3);
    emit("matmul", r, [&] { touch(a.matmul(b)); });
    emit("inverse", r, [&] { touch(a.linearalg.inverse()); });
    emit("det", r, [&] { touch(a.linearalg.det()); });
    emit("cholesky", r, [&] { touch(spd.linearalg.cholesky()); });
    emit("lu_solve", r, [&] { touch(a.linearalg.lu_solve(b)); });
    emit("qr_r", r, [&] { touch(a.linearalg.qr_r()); });
    if (n <= 512) emit("svd_s", r, [&] { touch(a.linearalg.svd_s()); });
    if (n <= 512) emit("eigvalsh", r, [&] { touch(spd.linearalg.eigvalsh()); });
  }
}

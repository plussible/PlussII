// Times pluss::Series operations and prints one JSON object per line:
//   {"lib":"pluss","op":"add","n":10000000,"ms":1.23,"reps":20}
// ms is the median of `reps` timed calls after warm-up. The same workloads run in series_bench.py for numpy and torch.
// Usage: series_bench [--quick | --probe]
// --probe times the pieces of an elementwise call (allocation, threads, the loop itself) apart from the library, to find where
// a platform spends its time; it prints the same JSON lines.
#include <pluss/pluss.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <new>
#include <string>
#include <thread>
#include <vector>

namespace {

volatile double sink = 0.0;

double median_ms(int reps, const std::function<void()> &fn) {
  fn();
  fn(); // warm-up
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    const auto t0 = std::chrono::steady_clock::now();
    fn();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}

void emit(const char *op, std::int64_t n, int reps, const std::function<void()> &fn) {
  std::printf("{\"lib\":\"pluss\",\"op\":\"%s\",\"n\":%lld,\"ms\":%.6f,\"reps\":%d}\n", op, (long long)n,
              median_ms(reps, fn), reps);
  std::fflush(stdout);
}

// Read the first byte of the result so a deferred computation cannot be skipped; the read costs nothing next to the op.
void touch(const pluss::Series &s) { sink = sink + *static_cast<const volatile unsigned char *>(static_cast<const void *>(s.raw_data())); }

int reps_for(std::int64_t n, bool quick) {
  if (quick) return 5;
  return n <= 100000 ? 200 : 20;
}

} // namespace

// Pieces of `c = a + b` over n floats, each timed as the median of reps calls.
int probe() {
  const std::int64_t n = 10000000;
  const std::size_t bytes = std::size_t(n) * sizeof(float);
  std::vector<float> a(n, 1.5f), b(n, 2.5f), c(n, 0.0f);
  const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
  auto loop = [&](std::int64_t b0, std::int64_t b1) {
    const float *ap = a.data(), *bp = b.data();
    float *cp = c.data();
    for (std::int64_t i = b0; i < b1; ++i) cp[i] = ap[i] + bp[i];
  };
  std::printf("{\"lib\":\"probe\",\"op\":\"threads\",\"n\":%u,\"ms\":0,\"reps\":0}\n", hw);
  emit("loop_1thread", n, 20, [&] { loop(0, n); sink = sink + c[n / 2]; });
  for (unsigned t : {2u, 4u}) {
    if (t > hw && t != 2) continue;
    const std::string name = "loop_" + std::to_string(t) + "threads_spawned";
    emit(name.c_str(), n, 20, [&] {
      std::vector<std::thread> w;
      for (unsigned k = 1; k < t; ++k) w.emplace_back(loop, n * k / t, n * (k + 1) / t);
      loop(0, n / t);
      for (auto &x : w) x.join();
      sink = sink + c[n / 2];
    });
  }
  emit("thread_spawn_join_x4", 4, 200, [&] {
    std::vector<std::thread> w;
    for (int k = 0; k < 4; ++k) w.emplace_back([] {});
    for (auto &x : w) x.join();
  });
  emit("alloc_touch_free_40MB", n, 20, [&] {
    char *p = static_cast<char *>(::operator new(bytes, std::align_val_t(64)));
    for (std::size_t i = 0; i < bytes; i += 4096) p[i] = 1;
    sink = sink + p[bytes / 2];
    ::operator delete(p, std::align_val_t(64));
  });
  for (std::int64_t m : {std::int64_t(100000), std::int64_t(1000000)}) {
    std::vector<float> x(m, 1.5f), y(m, 2.5f), z(m, 0.0f);
    emit("loop_1thread", m, 200, [&] {
      const float *xp = x.data(), *yp = y.data();
      float *zp = z.data();
      for (std::int64_t i = 0; i < m; ++i) zp[i] = xp[i] + yp[i];
      sink = sink + z[m / 2];
    });
    emit("series_empty", m, 200, [&] { touch(pluss::series::empty({m}, pluss::ScalarType::Float32)); });
    emit("series_zeros", m, 200, [&] { touch(pluss::series::zeros({m}, pluss::ScalarType::Float32)); });
  }
  for (std::int64_t m : {std::int64_t(1), std::int64_t(1000), std::int64_t(100000), std::int64_t(1000000), n}) {
    auto x = pluss::series::ones({m}, pluss::ScalarType::Float32);
    auto y = pluss::series::ones({m}, pluss::ScalarType::Float32);
    emit("series_add", m, m <= 100000 ? 200 : 20, [&] { touch(x.add(y)); });
  }
  {
    auto x = pluss::series::ones({n}, pluss::ScalarType::Float32);
    auto y = pluss::series::ones({n}, pluss::ScalarType::Float32);
    emit("series_exp", n, 20, [&] { touch(x.exp()); });
    emit("series_sum", n, 20, [&] { sink = sink + x.sum().item<double>(); });
  }
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1 && std::string(argv[1]) == "--probe") return probe();
  // Correctness guard: a timing of a wrong or skipped result is worthless.
  {
    auto o = pluss::series::ones({64, 64}, pluss::ScalarType::Float32);
    if (o.matmul(o).sum().item<double>() != 64.0 * 64 * 64) { std::fprintf(stderr, "matmul check failed\n"); return 1; }
    auto v = pluss::series::arange(0.0, 8.0).flip({0});
    if ((v.sort() - pluss::series::arange(0.0, 8.0)).abs().sum().item<double>() != 0.0) { std::fprintf(stderr, "sort check failed\n"); return 1; }
  }
  const bool quick = argc > 1 && std::string(argv[1]) == "--quick";
  const std::vector<std::int64_t> sizes = quick ? std::vector<std::int64_t>{1000, 1000000}
                                                : std::vector<std::int64_t>{1000, 100000, 10000000};
  for (auto n : sizes) {
    const int r = reps_for(n, quick);
    auto a = pluss::series::randn({n}, pluss::ScalarType::Float32, 1);
    auto b = pluss::series::randn({n}, pluss::ScalarType::Float32, 2);
    auto cond = a.gt(0.0);
    emit("add", n, r, [&] { touch(a.add(b)); });
    emit("mul", n, r, [&] { touch(a.mul(b)); });
    emit("exp", n, r, [&] { touch(a.exp()); });
    emit("sin", n, r, [&] { touch(a.sin()); });
    emit("relu", n, r, [&] { touch(a.relu()); });
    emit("where", n, r, [&] { touch(a.where(cond, b)); });
    emit("sum", n, r, [&] { touch(a.sum()); });
    emit("mean", n, r, [&] { touch(a.mean()); });
    emit("std", n, r, [&] { touch(a.std(true)); });
    emit("cumsum", n, r, [&] { touch(a.cumsum(0, false)); });
    emit("cumprod", n, r, [&] { touch(a.cumprod(0, false)); });
    emit("sort", n, quick ? 3 : (n <= 100000 ? 50 : 5), [&] { touch(a.sort()); });
    emit("argsort", n, quick ? 3 : (n <= 100000 ? 50 : 5), [&] { touch(a.argsort()); });
  }
  // Row reductions on a matrix: 1000 rows by 1000 columns.
  {
    auto m = pluss::series::randn({1000, 1000}, pluss::ScalarType::Float32, 3);
    const int r = quick ? 5 : 50;
    emit("sum_dim1", 1000000, r, [&] { touch(m.sum(1, false)); });
    emit("softmax_dim1", 1000000, r, [&] { touch(m.softmax(1)); });
    emit("logsumexp_dim1", 1000000, r, [&] { touch(m.logsumexp(1)); });
  }
  // Matrix product, n x n by n x n.
  for (std::int64_t n : quick ? std::vector<std::int64_t>{128, 512} : std::vector<std::int64_t>{64, 256, 1024}) {
    auto x = pluss::series::randn({n, n}, pluss::ScalarType::Float32, 4);
    auto y = pluss::series::randn({n, n}, pluss::ScalarType::Float32, 5);
    emit("matmul", n, quick ? 3 : (n <= 256 ? 100 : 10), [&] { touch(x.matmul(y)); });
  }
  // Fast Fourier transform of a real signal of length n.
  for (std::int64_t n : quick ? std::vector<std::int64_t>{1024} : std::vector<std::int64_t>{1024, 65536, 1048576}) {
    auto x = pluss::series::randn({n}, pluss::ScalarType::Float32, 6);
    const int r = quick ? 3 : (n <= 65536 ? 100 : 10);
    emit("fft", n, r, [&] { touch(x.fft().abs()); });
    emit("rfft", n, r, [&] { touch(x.rfft().abs()); });
  }
  return 0;
}

// Times pluss::Series operations and prints one JSON object per line:
//   {"lib":"pluss","op":"add","n":10000000,"ms":1.23,"reps":20}
// ms is the median of `reps` timed calls after warm-up. The same workloads run in series_bench.py for numpy and torch.
// Usage: series_bench [--quick]
#include <pluss/pluss.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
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

int main(int argc, char **argv) {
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

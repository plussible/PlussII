// Series gradient tape benchmark: the cost of one taped evaluation on one thread, and taped work under parfor.
// The objective is the negative log-likelihood of an N-step GARCH(1,1) recurrence (about 9 taped scalar
// operations per step). Usage: series_tape_bench [steps=800] [reps=30] [evaluations=32]
#include <pluss/pluss.h>
#include <pluss/tils/kit/parallel.h>

#include "CodeM/core/SeriesTape.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

using namespace pluss;
namespace st = pluss::codem::series_tape;

namespace {

Series nll(const Series& w, const Series& a, const Series& b, const std::vector<double>& r) {
  Series h = w.div(make_series(1.0).to(ScalarType::Float64).sub(a).sub(b));
  Series total = make_series(0.0).to(ScalarType::Float64);
  double prev = 0.0;
  for (std::size_t t = 0; t < r.size(); ++t) {
    if (t > 0) h = w.add(a.mul(prev * prev)).add(b.mul(h));
    total = total.add(h.log().add(h.reciprocal().mul(r[t] * r[t])).mul(0.5));
    prev = r[t];
  }
  return total;
}

Series leaf(double v) {
  Series x = make_series(v).to(ScalarType::Float64);
  st::set_tracks_slope(x, true);
  st::set_keep_sensitivity(x, true);
  return x;
}

double ms_since(std::chrono::steady_clock::time_point t0) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

unsigned long long bits(const Series& x) {
  const double v = st::sensitivity(x)->item<double>();
  unsigned long long u;
  std::memcpy(&u, &v, 8);
  return u;
}

}  // namespace

int main(int argc, char** argv) {
  const int steps = argc > 1 ? std::atoi(argv[1]) : 800;
  const int reps = argc > 2 ? std::atoi(argv[2]) : 30;
  const int evals = argc > 3 ? std::atoi(argv[3]) : 32;
  std::vector<double> r(static_cast<std::size_t>(steps));
  unsigned s = 12345;
  for (auto& x : r) {
    s = s * 1664525u + 1013904223u;
    x = (double(s >> 8) / double(1 << 24) - 0.5) * 0.2;
  }

  // One thread: forward, then the reverse sweep; the minimum over the repetitions.
  double fwd = 1e18, total = 1e18;
  Series w, a, b, loss;
  for (int k = 0; k < reps; ++k) {
    w = leaf(0.01); a = leaf(0.1); b = leaf(0.8);
    const auto t0 = std::chrono::steady_clock::now();
    loss = nll(w, a, b, r);
    const double f = ms_since(t0);
    st::BackpropOptions o;
    o.keep_source_links = false;
    st::backpropagate(loss, std::nullopt, o);
    fwd = std::min(fwd, f);
    total = std::min(total, ms_since(t0));
  }
  std::printf("hardware_threads %u steps %d reps %d\n", std::thread::hardware_concurrency(), steps, reps);
  std::printf("one thread: forward %.3f ms, backward %.3f ms, forward+backward %.3f ms\n", fwd, total - fwd, total);
  std::printf("check: loss=%.17g gw=%016llx ga=%016llx gb=%016llx\n", loss.item<double>(), bits(w), bits(a), bits(b));

  // Many evaluations, serial and under parfor; the minimum of 3 runs of each.
  Series W = leaf(0.01), A = leaf(0.1), B = leaf(0.8);
  auto own = [&](std::int64_t) {
    Series x = leaf(0.01), y = leaf(0.1), z = leaf(0.8);
    st::BackpropOptions o; o.keep_source_links = false;
    st::backpropagate(nll(x, y, z, r), std::nullopt, o);
  };
  auto shared = [&](std::int64_t) {
    st::BackpropOptions o; o.keep_source_links = false; o.reset_sensitivity_before_run = false;
    st::backpropagate(nll(W, A, B, r), std::nullopt, o);
  };
  auto untaped = [&](std::int64_t) {
    Series x = make_series(0.01).to(ScalarType::Float64), y = make_series(0.1).to(ScalarType::Float64),
           z = make_series(0.8).to(ScalarType::Float64);
    (void)nll(x, y, z, r);
  };
  auto best = [&](auto&& body, bool par) {
    double m = 1e18;
    for (int k = 0; k < 3; ++k) {
      const auto t0 = std::chrono::steady_clock::now();
      if (par) pluss::tils::parfor(static_cast<std::int64_t>(evals), [&](std::int64_t i) { body(i); return 0; });
      else for (int i = 0; i < evals; ++i) body(i);
      m = std::min(m, ms_since(t0));
    }
    return m;
  };
  std::printf("%d evaluations, ms: serial / parfor\n", evals);
  std::printf("  without the tape          %9.1f / %9.1f\n", best(untaped, false), best(untaped, true));
  std::printf("  taped, own leaves         %9.1f / %9.1f\n", best(own, false), best(own, true));
  std::printf("  taped, shared leaves      %9.1f / %9.1f\n", best(shared, false), best(shared, true));
  return 0;
}

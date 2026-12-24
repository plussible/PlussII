// pluss::tils::parfor, parmap, spawn, wait, next, threads: correctness, reproducibility, errors, nesting, tasks,
// and Series work from many threads at once.
#include <pluss/core.h>
#include <pluss/tils/kit/parallel.h>
#include <pluss/tils.h>

#include <chrono>
#include <cmath>
#include <iostream>
#include <numeric>
#include <sstream>
#include <thread>

namespace tils = pluss::tils;
static int failures = 0;
static void expect(bool ok, const std::string& what) {
  std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
  failures += ok ? 0 : 1;
}
static double seconds_since(std::chrono::steady_clock::time_point t) {
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
}

// One simulated path: Series work inside the body (random numbers from the iteration's own seed, a cumulative sum).
static double path_value(std::uint64_t seed) {
  auto steps = pluss::series::randn({2000}, pluss::ScalarType::Float64, seed);
  return steps.cumsum(0).abs().mean().item<double>();
}

int main() {
  std::cout << "threads: " << tils::threads() << "\n";

  // 1. Every iteration runs once.
  std::vector<std::int64_t> squares(10000, -1);
  tils::parfor(10000, [&](std::int64_t i) { squares[i] = i * i; });
  bool all = true;
  for (std::int64_t i = 0; i < 10000; ++i) all = all && squares[i] == i * i;
  expect(all, "parfor runs every iteration exactly once");

  // 2. Series work in the body, with per-iteration seeds: the same results as a plain loop, with any number of threads.
  const std::int64_t paths = 400;
  std::vector<double> serial(paths);
  for (std::int64_t i = 0; i < paths; ++i) serial[i] = path_value(tils::derive_seed(42, i));
  std::vector<double> parallel(paths);
  tils::parfor(paths, [&](std::int64_t i, std::uint64_t seed) { parallel[i] = path_value(seed); }, {.seed = 42});
  expect(parallel == serial, "Series work in parallel gives exactly the plain loop's results (seeded per iteration)");
  const auto before = tils::threads();
  tils::threads(1);
  std::vector<double> one_thread(paths);
  tils::parfor(paths, [&](std::int64_t i, std::uint64_t seed) { one_thread[i] = path_value(seed); }, {.seed = 42});
  tils::threads(3);
  std::vector<double> three_threads(paths);
  tils::parfor(paths, [&](std::int64_t i, std::uint64_t seed) { three_threads[i] = path_value(seed); }, {.seed = 42});
  tils::threads(before);
  expect(one_thread == serial && three_threads == serial, "and with 1 or 3 threads too");

  // 3. parmap: numbers come back as one Series, other values as a vector, in order.
  const auto means = tils::parmap(paths, [](std::int64_t, std::uint64_t seed) { return path_value(seed); }, {.seed = 42});
  expect(means.numel() == paths && means.items<double>() == serial, "parmap of numbers is a Series, in order");
  const auto parts = tils::parmap(5, [](std::int64_t i) { return pluss::make_series(std::vector<double>(3, double(i))); });
  expect(parts.dim() == 2 && parts.size(0) == 5 && parts.select(0, 4).sum().item<double>() == 12.0, "parmap of Series stacks them, in order");

  // 3b. parfor returns what the body returns; loops over data; workers as a number; the body is not copied.
  const auto doubled = tils::parfor(100, [](std::int64_t i) { return 2.0 * double(i); });
  expect(doubled.sum().item<double>() == 9900.0, "parfor returns the body's values");
  const auto strikes = pluss::make_series({80.0, 90.0, 100.0});
  const auto from_series = tils::parfor(strikes, [](double k) { return k + 1.0; });
  expect(from_series.items<double>() == std::vector<double>({81.0, 91.0, 101.0}), "parfor over a Series gives numbers");
  const auto rows = tils::parfor(pluss::series::arange(0, 6, 1, pluss::ScalarType::Float64).reshape({3, 2}),
                                 [](const pluss::Series& row) { return row.sum().item<double>(); }, 2);
  expect(rows.items<double>() == std::vector<double>({1.0, 5.0, 9.0}), "parfor over the rows of a Series, with 2 workers");
  std::vector<double> values = {1.0, 2.0, 3.0};
  tils::parfor(values, [](double& v) { v *= 10.0; });
  expect(values == std::vector<double>({10.0, 20.0, 30.0}), "parfor over a vector can change its elements");
  const auto listed = tils::parfor({1, 2, 3}, [](int v) { return v * v; });
  expect(listed.sum().item<std::int64_t>() == 14 && listed.select(0, 2).item<std::int64_t>() == 9, "parfor over a braced list");
  const auto note = pluss::make_note({"alpha", "be", "gamma"});
  const auto lengths = tils::parfor(note, [](std::string_view word) { return std::int64_t(word.size()); });
  expect(lengths.sum().item<std::int64_t>() == 12 && lengths.select(0, 1).item<std::int64_t>() == 2, "parfor over the texts of a Note");
  const auto upper = tils::parfor(note, [](const std::string& word) { return word + "!"; });
  expect(upper == std::vector<std::string>({"alpha!", "be!", "gamma!"}), "a Note body may take std::string, and text comes back as a vector");
  const auto named = tils::parfor(std::vector<std::string>{"a", "b"}, [](const std::string& s, std::uint64_t seed) { return s + std::to_string(seed % 10); }, {.seed = 3});
  expect(named.size() == 2, "a data body may take the iteration's seed");
  std::string uneven;
  try {
    (void)tils::parfor(3, [](std::int64_t i) { return pluss::make_series(std::vector<double>(std::size_t(i + 1), 0.0)); });
  } catch (const pluss::Error& e) {
    uneven = e.message();
  }
  expect(uneven.find("different shapes") != std::string::npos, "series of different shapes are an error that says so");
  struct Counter {
    std::atomic<std::int64_t> count{0};
    void operator()(std::int64_t) { ++count; }
  } counter;
  tils::parfor(500, counter, 4);
  expect(counter.count.load() == 500, "an object passed as the body keeps what it stored");

  // 3c. What the body prints comes out in iteration order.
  std::ostringstream captured;
  auto* old = std::cout.rdbuf(captured.rdbuf());
  tils::parfor(200, [](std::int64_t i) {
    std::this_thread::sleep_for(std::chrono::microseconds((i * 37) % 300));
    std::cout << "line " << i << "\n";
    tils::println("println {}", i);
  });
  std::cout.rdbuf(old);
  std::string wanted;
  for (int i = 0; i < 200; ++i) wanted += "line " + std::to_string(i) + "\nprintln " + std::to_string(i) + "\n";
  expect(captured.str() == wanted, "printed output is in iteration order");

  // 4. An error names its iteration, and the loop stops starting new ones.
  std::atomic<std::int64_t> ran{0};
  std::string message;
  try {
    tils::parfor(100000, [&](std::int64_t i) {
      ++ran;
      if (i == 17) PLUSS_FAIL("bad input in row 17");
    });
  } catch (const pluss::Error& e) {
    message = e.message();
  }
  expect(message.find("parfor: iteration 17 failed: bad input in row 17") != std::string::npos, "an error names the iteration: " + message);
  expect(ran.load() < 100000, "and the iterations not yet started do not run (" + std::to_string(ran.load()) + " of 100000 ran)");

  // 5. Nested parfor runs in place; a parfor of independent Series work matches its serial loop.
  std::vector<double> grid(20 * 30);
  tils::parfor(20, [&](std::int64_t r) {
    tils::parfor(30, [&](std::int64_t c) { grid[r * 30 + c] = double(r) * 100 + double(c); });
  });
  bool grid_ok = true;
  for (int r = 0; r < 20; ++r)
    for (int c = 0; c < 30; ++c) grid_ok = grid_ok && grid[r * 30 + c] == r * 100 + c;
  expect(grid_ok, "a parfor inside a parfor runs its iterations in place");

  // 6. spawn / get / ready / wait / next / cancel.
  auto answer = tils::spawn([] { return path_value(7); });
  auto nothing = tils::spawn([] {});
  tils::wait(answer, nothing);
  expect(answer.ready() && answer.get() == path_value(7), "spawn runs in the background and get() returns its value");
  auto slow = tils::spawn([] { std::this_thread::sleep_for(std::chrono::milliseconds(100)); return 5; });
  tils::wait(slow);
  expect(slow.ready() && slow.wait_for(1e300), "wait() returns only once a task still running has finished");
  auto failing = tils::spawn([]() -> double { PLUSS_FAIL("could not load the file"); });
  std::string spawn_error;
  try { (void)failing.get(); } catch (const pluss::Error& e) { spawn_error = e.message(); }
  expect(spawn_error.find("spawn: the task failed: could not load the file") != std::string::npos, "a failed task raises its error at get(): " + spawn_error);
  // A task that waits for another never deadlocks, even on one thread.
  tils::threads(1);
  auto outer = tils::spawn([] {
    auto inner = tils::spawn([] { return 21; });
    return inner.get() * 2;
  });
  expect(outer.get() == 42, "a task waiting for another task finishes, even with one thread");
  // cancel(): a task stuck behind a long one is cancelled before it starts.
  auto long_task = tils::spawn([] { std::this_thread::sleep_for(std::chrono::milliseconds(300)); return 1; });
  auto queued = tils::spawn([] { return 2; });
  const bool cancelled = queued.cancel();
  std::string cancel_error;
  try { (void)queued.get(); } catch (const pluss::Error& e) { cancel_error = e.message(); }
  expect(cancelled && cancel_error.find("cancelled") != std::string::npos && long_task.get() == 1, "cancel() stops a task that has not started");
  tils::threads(before);
  // next(): results in the order they finish. Three workers, so that no task waits for another and the sleeps alone decide the order.
  tils::threads(3);
  std::vector<tils::Future<int>> futures;
  for (int ms : {600, 50, 300}) futures.push_back(tils::spawn([ms] { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); return ms; }));
  std::vector<int> order;
  for (int k = 0; k < 3; ++k) order.push_back(futures[tils::next(futures)].get());
  expect(order == std::vector<int>({50, 300, 600}), "next() gives the futures in the order they finish");
  tils::threads(before);

  // Waiting inside a task on a task it started: with one thread, the waiting thread has to run it itself.
  tils::threads(1);
  auto waits = tils::spawn([] {
    auto inner = tils::spawn([] { return 2; });
    tils::wait(inner);
    std::vector<tils::Future<int>> more;
    for (int i = 0; i < 3; ++i) more.push_back(tils::spawn([i] { return i; }));
    int sum = inner.get();
    for (int k = 0; k < 3; ++k) sum += more[tils::next(more)].get();
    return sum;
  });
  expect(waits.wait_for(20.0) && waits.get() == 5, "wait() and next() inside a task do not deadlock");
  tils::threads(before);

  // The number of threads cannot be changed from inside parallel work: an error, not a crash.
  std::string resize_error;
  try {
    tils::spawn([] { tils::threads(2); }).get();
  } catch (const pluss::Error& e) {
    resize_error = e.message();
  }
  expect(resize_error.find("outside parallel work") != std::string::npos, "threads(n) inside a task is an error");

  // 7. Thread safety under load: many Series pipelines at once give the serial answers, again and again.
  bool stable = true;
  for (int round = 0; round < 5; ++round) {
    const auto got = tils::parmap(256, [](std::int64_t i) {
      auto x = pluss::series::randn({64, 64}, pluss::ScalarType::Float64, std::uint64_t(i + 1));
      return x.matmul(x.transpose(0, 1)).sum().item<double>() + x.sort(1).max().item<double>();
    });
    for (std::int64_t i = 0; i < 256; i += 37) {
      auto x = pluss::series::randn({64, 64}, pluss::ScalarType::Float64, std::uint64_t(i + 1));
      const double want = x.matmul(x.transpose(0, 1)).sum().item<double>() + x.sort(1).max().item<double>();
      stable = stable && got.items<double>()[i] == want;
    }
  }
  expect(stable, "256 concurrent Series pipelines (matmul, sort, reductions) match the serial answers, 5 rounds");

  // 8. It is faster: heavy independent work.
  auto heavy = [](std::int64_t i) { return path_value(std::uint64_t(i + 100)) + path_value(std::uint64_t(i + 200)); };
  auto t0 = std::chrono::steady_clock::now();
  double s = 0;
  for (std::int64_t i = 0; i < 300; ++i) s += heavy(i);
  const double serial_seconds = seconds_since(t0);
  t0 = std::chrono::steady_clock::now();
  const auto p = tils::parmap(300, heavy);
  const double parallel_seconds = seconds_since(t0);
  expect(std::abs(p.sum().item<double>() - s) < 1e-6 * std::abs(s), "same total in parallel");
  std::cout << "     serial " << serial_seconds << " s, parallel " << parallel_seconds << " s, speedup "
            << serial_seconds / parallel_seconds << "x on " << tils::threads() << " threads\n";

  std::cout << (failures ? "FAILED: " + std::to_string(failures) : std::string("all checks passed")) << "\n";
  return failures ? 1 : 0;
}

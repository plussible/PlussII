#pragma once
#include "MSharp/CpuBudget.h"
#include <exception>
#include <atomic>
#include <cstdint>
#include <algorithm>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <system_error>
#include <thread>
#include <vector>

namespace pluss::msharp {

// Per-thread flags. They are functions defined in a library (OpsInternal.cpp), not `inline thread_local` variables: code that is compiled
// by a just-in-time compiler (the notebook engine) cannot resolve a thread-local variable defined in a header, but it can call a function.
// parallel_worker_flag(): true on a thread that runs part of a parallel Series operation, so nested work stays on that thread.
// pool_thread_flag(): true on a thread of the pluss::tils task pool.
bool& parallel_worker_flag() noexcept;
bool& pool_thread_flag() noexcept;
// How many parallel loops are running anywhere in the process. The notebook engine asks from its own thread, so it cannot read a
// per-thread flag of the thread that runs the cell; it must not send that thread back to the cell's start while a loop runs.
std::atomic<int>& loops_active() noexcept;
struct LoopActive {
  LoopActive() noexcept { loops_active().fetch_add(1, std::memory_order_relaxed); }
  ~LoopActive() { loops_active().fetch_sub(1, std::memory_order_relaxed); }
  LoopActive(const LoopActive&) = delete;
  LoopActive& operator=(const LoopActive&) = delete;
};

// Stopping long work, the way Python does: a signal handler only sets a flag, and code that runs for a long time looks at it at
// points where stopping is safe (PyErr_CheckSignals). stop_requested_flag() is set by the notebook engine when the user stops a
// cell; check_stop() raises pluss::Error ("pluss: interrupted") when it is set. Parallel loops stop taking blocks and the calling
// thread raises after they end; every Series allocation checks, so a loop of Series operations (a solver, a training loop) stops
// within one operation. Both are defined in a library, not here, so the notebook's just-in-time compiler never meets them as data.
std::atomic<bool>& stop_requested_flag() noexcept;
[[noreturn]] void throw_stop_requested();
inline void check_stop() {
  if (stop_requested_flag().load(std::memory_order_relaxed)) throw_stop_requested();
}

// Count active PlussTils jobs, excluding idle pool threads.
std::atomic<unsigned>& active_tasks() noexcept;
struct TaskActive {
  TaskActive() noexcept { active_tasks().fetch_add(1, std::memory_order_relaxed); }
  ~TaskActive() { active_tasks().fetch_sub(1, std::memory_order_relaxed); }
  TaskActive(const TaskActive&) = delete;
};
struct WorkerScope {
  bool previous = parallel_worker_flag();
  WorkerScope() noexcept { parallel_worker_flag() = true; }
  ~WorkerScope() { parallel_worker_flag() = previous; }
  WorkerScope(const WorkerScope&) = delete;
};

class ParallelRuntime final {
 public:
  ParallelRuntime() {
    const unsigned hw = cpu_budget().workers();
    const unsigned nworkers = (hw > 1) ? (hw - 1) : 0;
    workers_.reserve(nworkers);
    for (unsigned i = 0; i < nworkers; ++i) {
      try {
        workers_.emplace_back([this] { worker_loop_(); });
      } catch (const std::system_error&) {
        break; // A smaller pool remains usable under process thread limits.
      }
    }
  }

  ~ParallelRuntime() {
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
      ++generation_;
    }
    cv_start_.notify_all();
    for (auto& th : workers_) {
      if (th.joinable()) th.join();
    }
  }

  bool has_workers() const noexcept { return !workers_.empty(); }

  void run(std::int64_t begin, std::int64_t end, std::int64_t grain,
           const std::function<void(std::int64_t, std::int64_t)>& fn) {
    const std::int64_t n = end - begin;
    const std::int64_t num_blocks = 1 + (n - 1) / grain;
    if (num_blocks <= 1 || workers_.empty()) {
      fn(begin, end);
      return;
    }

    // Only one owner publishes work. A competing caller can make progress
    // locally, even when the owner is waiting for that caller to finish.
    LoopActive loop_active;
    WorkerScope mark;
    std::unique_lock<std::mutex> owner(call_mu_, std::try_to_lock);
    const auto available = static_cast<std::int64_t>(workers_.size()) -
                           active_tasks().load(std::memory_order_relaxed);
    if (!owner || available <= 0) {
      check_stop();
      fn(begin, end);
      check_stop();
      return;
    }
    const auto helpers = std::min(available, num_blocks - 1);
    {
      std::lock_guard<std::mutex> lock(mu_);
      fn_ = fn; // copy before publishing any work
      failure_ = nullptr;
      failed_.store(false, std::memory_order_relaxed);
      begin_ = begin;
      end_ = end;
      grain_ = grain;
      num_blocks_ = num_blocks;
      next_block_.store(0, std::memory_order_release);
      wanted_ = helpers;
      claimed_ = 0;
      remaining_.store(helpers + 1, std::memory_order_release);
      ++generation_;
    }

    for (std::int64_t i = 0; i < helpers; ++i) cv_start_.notify_one();

    run_blocks_();
    // Retire the caller and unclaimed places under the same lock that
    // guards joining. Late workers cannot touch this generation's state.
    std::unique_lock<std::mutex> lock(mu_);
    const auto retiring = 1 + wanted_ - claimed_;
    wanted_ = claimed_;
    if (remaining_.fetch_sub(retiring, std::memory_order_acq_rel) != retiring)
      cv_done_.wait(lock, [&] { return remaining_.load(std::memory_order_acquire) == 0; });
    fn_ = nullptr;
    auto error = std::move(failure_);
    lock.unlock();
    if (error) std::rethrow_exception(error);
    check_stop();  // the blocks not taken were skipped because a stop was asked for
  }

 private:
  void run_blocks_() {
    while (true) {
      const std::int64_t b = next_block_.fetch_add(1, std::memory_order_relaxed);
      if (b >= num_blocks_ || failed_.load(std::memory_order_relaxed) || stop_requested_flag().load(std::memory_order_relaxed)) break;
      const std::int64_t b0 = begin_ + b * grain_;
      const std::int64_t b1 = std::min(end_, b0 + grain_);
      try {
        fn_(b0, b1);
      } catch (...) {
        // The caller joins all participants before reading or rethrowing.
        if (!failed_.exchange(true, std::memory_order_relaxed)) failure_ = std::current_exception();
        break;
      }
    }
  }

  void worker_loop_() {
    parallel_worker_flag() = true;
    std::uint64_t seen_generation = 0;
    std::unique_lock<std::mutex> lock(mu_);
    while (true) {
      cv_start_.wait(lock, [&] { return stop_ || generation_ != seen_generation; });
      if (stop_) break;
      seen_generation = generation_;
      if (claimed_ >= wanted_) continue;  // this call has all the workers it asked for
      ++claimed_;
      lock.unlock();

      run_blocks_();
      if (remaining_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
        std::lock_guard<std::mutex> done_lock(mu_);
        cv_done_.notify_one();
      }

      lock.lock();
    }
    parallel_worker_flag() = false;
  }

  std::mutex call_mu_;
  std::atomic<bool> failed_{false};
  std::exception_ptr failure_;
  std::mutex mu_;
  std::condition_variable cv_start_;
  std::condition_variable cv_done_;
  std::vector<std::thread> workers_;

  bool stop_ = false;
  std::uint64_t generation_ = 0;

  std::function<void(std::int64_t, std::int64_t)> fn_;
  std::int64_t begin_ = 0;
  std::int64_t end_ = 0;
  std::int64_t grain_ = 1;
  std::int64_t num_blocks_ = 0;
  std::int64_t wanted_ = 0;   // workers asked to join the current call (under mu_)
  std::int64_t claimed_ = 0;  // workers that have joined it (under mu_)
  std::atomic<std::int64_t> next_block_{0};
  std::atomic<std::int64_t> remaining_{0};
};

inline ParallelRuntime& runtime_() {
  static ParallelRuntime rt;
  return rt;
}

// Thread-parallel for CPU backed by a persistent worker pool.
inline void parallel_for(std::int64_t begin, std::int64_t end, std::int64_t grain,
                         const std::function<void(std::int64_t, std::int64_t)>& fn) {
  if (end <= begin) return;
  if (grain <= 0) grain = 1;
  const std::int64_t n = end - begin;
  check_stop();
  if (n <= grain || parallel_worker_flag()) {
    fn(begin, end);
    check_stop();
    return;
  }
  auto& rt = runtime_();
  if (!rt.has_workers()) {
    WorkerScope mark;
    fn(begin, end);
    check_stop();
    return;
  }
  rt.run(begin, end, grain, fn);
}

} // namespace pluss::msharp

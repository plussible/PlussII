#pragma once

// Running your own work in parallel: a parallel loop (parfor), and tasks that run in the background (spawn, with wait
// and next to collect them). Every Series operation already spreads its own work over the cores; these are for running
// many independent pieces of work at once, such as the paths of a simulation or the models of a parameter sweep.
//
// parfor loops over indices or over data (a Series, a Note, a vector), and gives back what the body returns. What the
// body prints comes out in the order a plain loop would print it. The work runs on one pool of threads (threads() of
// them, the process CPU budget by default). Inside it, Series operations run on the thread they are called from, so the pieces do
// not compete for the cores. Each iteration can take its own random seed, derived from one base seed and its index, so
// a parallel simulation gives the same answer on every run and with any number of threads.

#include <pluss/core.h>
#include <pluss/exception.h>

#include "MSharp/Parallel.h"
#include "pluss/tils/kit/rng_seed.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <concepts>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <exception>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <streambuf>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace pluss::tils {

// How a parallel loop is run.
struct ParforOptions {
  std::int64_t workers = 0;           // at most this many threads at once; 0: all of threads()
  std::int64_t chunk = 0;             // iterations taken at a time by a thread; 0: chosen from n and the threads
  std::optional<std::uint64_t> seed;  // base of the iterations' seeds; unset: rng_seed()
  bool ordered = true;                // what the body prints to std::cout comes out in iteration order
};

#if defined(_WIN32) && !defined(_WINDOWS_)
// The standard library's sleep_for calls a function that only the static runtime library holds, which a notebook cell cannot reach;
// the system's own Sleep is always there.
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long milliseconds);
#endif

namespace detail {

// Gives up the processor for about a millisecond.
inline void nap_ms() {
#if defined(_WIN32)
  Sleep(1);
#else
  std::this_thread::sleep_for(std::chrono::milliseconds(1));
#endif
}

// What the exception being handled says, read inside its catch block. The text is taken there, and not through a saved
// std::exception_ptr, so that it does not depend on the runtime's copy of the exception (a notebook cell on Windows keeps
// its exceptions in memory the runtime cannot copy from).
inline std::string handled_text() {
  try {
    throw;
  } catch (const pluss::Error& e) {
    return e.message();
  } catch (const std::exception& e) {
    return e.what();
  } catch (...) {
    return "an exception that is not a std::exception";
  }
}

// The threads that run parfor iterations and spawned tasks. Its threads are marked as workers, so a Series operation
// inside them runs on that thread instead of handing its work to the cores again.
class TaskPool {
 public:
  static TaskPool& instance() {
    static TaskPool pool;
    return pool;
  }

  std::int64_t size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<std::int64_t>(threads_.size());
  }

  // Changes the number of threads: the work queued so far is kept, and finishes on the new threads.
  void resize(std::int64_t count) {
    count = std::max<std::int64_t>(1, count);
    stop_threads_();
    start_threads_(count);
  }

  void submit(std::function<void()> job) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      queue_.push_back(std::move(job));
    }
    ready_.notify_one();
  }

  // Whether the calling thread is one of the pool's: work started from inside the pool runs where it is.
  static bool inside() noexcept { return in_pool_(); }

  ~TaskPool() { stop_threads_(); }

 private:
  TaskPool() {
    const auto cores = static_cast<std::int64_t>(pluss::msharp::cpu_budget().workers());
    start_threads_(cores);
  }

  static bool& in_pool_() noexcept { return pluss::msharp::pool_thread_flag(); }

  void start_threads_(std::int64_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_ = false;
    for (std::int64_t i = 0; i < count; ++i) {
      threads_.emplace_back([this] {
        in_pool_() = true;
        pluss::msharp::parallel_worker_flag() = true;  // Series operations here run on this thread
        while (true) {
          std::function<void()> job;
          {
            std::unique_lock<std::mutex> wait_lock(mutex_);
            ready_.wait(wait_lock, [this] { return stopping_ || !queue_.empty(); });
            if (stopping_) return;
            job = std::move(queue_.front());
            queue_.pop_front();
          }
          pluss::msharp::TaskActive active;
          job();
        }
      });
    }
  }

  void stop_threads_() {
    std::vector<std::thread> old;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stopping_ = true;
      old.swap(threads_);
    }
    ready_.notify_all();
    for (auto& thread : old) {
      if (thread.joinable()) thread.join();
    }
  }

  mutable std::mutex mutex_;
  std::condition_variable ready_;
  std::deque<std::function<void()>> queue_;
  std::vector<std::thread> threads_;
  bool stopping_ = false;
};

// Marks the calling thread as a worker while a loop runs on it too, and restores it afterwards.
class WorkerMark {
 public:
  WorkerMark() : saved_(pluss::msharp::parallel_worker_flag()) { pluss::msharp::parallel_worker_flag() = true; }
  ~WorkerMark() { pluss::msharp::parallel_worker_flag() = saved_; }
  WorkerMark(const WorkerMark&) = delete;
  WorkerMark& operator=(const WorkerMark&) = delete;

 private:
  bool saved_;
};

// Calls body(i) or body(i, seed), whichever the body takes.
template <class Body>
decltype(auto) call_iteration(Body& body, std::int64_t i, std::uint64_t base) {
  if constexpr (std::is_invocable_v<Body&, std::int64_t, std::uint64_t>) {
    return body(i, derive_seed(base, static_cast<std::uint64_t>(i)));
  } else {
    static_assert(std::is_invocable_v<Body&, std::int64_t>,
                  "parfor: the body must take the iteration index (std::int64_t), or the index and its seed");
    return body(i);
  }
}

// Printing in order. While a loop runs, std::cout writes through this buffer. Each chunk of iterations has its own
// text: the earliest chunk still running writes straight out, a later one is held until those before it have finished.
class OrderedOutput : public std::streambuf {
 public:
  // One loop's place in the output.
  struct Loop {
    std::streambuf* out = nullptr;
    std::int64_t front = 0;                        // the chunk whose text may be written now
    std::map<std::int64_t, std::string> finished;  // chunks done ahead of their turn
  };
  struct Chunk {
    Loop* loop = nullptr;
    std::int64_t number = 0;
    std::string held;
  };

  static OrderedOutput& instance() {
    static OrderedOutput output;
    return output;
  }

  void begin_loop(Loop& loop) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (loops_++ == 0) {
      real_ = std::cout.rdbuf();
      std::cout.rdbuf(this);
    }
    loop.out = real_;
  }

  void end_loop(Loop& loop) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [number, text] : loop.finished) write_(loop.out, text);  // after an error some numbers never came
    loop.finished.clear();
    loop.out->pubsync();
    if (--loops_ == 0 && std::cout.rdbuf() == this) std::cout.rdbuf(real_);
  }

  void begin_chunk(Chunk& chunk) {
    std::lock_guard<std::mutex> lock(mutex_);
    chunks_[std::this_thread::get_id()] = &chunk;
  }

  void end_chunk(Chunk& chunk) {
    std::lock_guard<std::mutex> lock(mutex_);
    chunks_.erase(std::this_thread::get_id());
    Loop& loop = *chunk.loop;
    if (chunk.number != loop.front) {
      loop.finished[chunk.number] = std::move(chunk.held);
      return;
    }
    write_(loop.out, chunk.held);
    ++loop.front;
    for (auto it = loop.finished.find(loop.front); it != loop.finished.end(); it = loop.finished.find(loop.front)) {
      write_(loop.out, it->second);
      loop.finished.erase(it);
      ++loop.front;
    }
    loop.out->pubsync();
  }

 protected:
  int_type overflow(int_type c) override {
    if (traits_type::eq_int_type(c, traits_type::eof())) return traits_type::not_eof(c);
    const char one = traits_type::to_char_type(c);
    xsputn(&one, 1);
    return c;
  }

  std::streamsize xsputn(const char* text, std::streamsize count) override {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = chunks_.find(std::this_thread::get_id());
    if (it == chunks_.end()) return real_->sputn(text, count);  // a thread that is not running a loop
    Chunk& chunk = *it->second;
    if (chunk.number != chunk.loop->front) {
      chunk.held.append(text, static_cast<std::size_t>(count));
      return count;
    }
    write_(chunk.loop->out, chunk.held);
    chunk.held.clear();
    return chunk.loop->out->sputn(text, count);
  }

  int sync() override {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = chunks_.find(std::this_thread::get_id());
    if (it == chunks_.end()) return real_->pubsync();
    return it->second->number == it->second->loop->front ? it->second->loop->out->pubsync() : 0;
  }

 private:
  static void write_(std::streambuf* out, const std::string& text) {
    if (!text.empty()) out->sputn(text.data(), static_cast<std::streamsize>(text.size()));
  }

  std::mutex mutex_;
  std::streambuf* real_ = nullptr;
  std::int64_t loops_ = 0;
  std::map<std::thread::id, Chunk*> chunks_;
};

// Runs call(i, base) for every i in [begin, end) on the pool.
template <class Call>
void run_loop(std::int64_t begin, std::int64_t end, Call&& call, const ParforOptions& options) {
  PLUSS_CHECK(options.workers >= 0, "parfor: workers must be 0 (all threads) or more, got " + std::to_string(options.workers));
  PLUSS_CHECK(options.chunk >= 0, "parfor: chunk must be 0 (chosen for you) or more, got " + std::to_string(options.chunk));
  if (end <= begin) return;
  pluss::msharp::LoopActive loop_active;  // the notebook engine does not send a cell back to its start while a loop runs
  const std::uint64_t base = options.seed.value_or(rng_seed());
  const std::int64_t n = end - begin;
  auto& pool = TaskPool::instance();
  const std::int64_t available = options.workers > 0 ? std::min(options.workers, pool.size()) : pool.size();
  if (TaskPool::inside() || pluss::msharp::parallel_worker_flag() || available <= 1 || n == 1) {
    WorkerMark mark;
    for (std::int64_t i = begin; i < end; ++i) {
      pluss::msharp::check_stop();
      try {
        call(i, base);
      } catch (...) {
        PLUSS_FAIL("parfor: iteration " + std::to_string(i) + " failed: " + handled_text());
      }
    }
    return;
  }
  // Iterations are taken a chunk at a time, so a slow iteration does not hold up the others; by default each thread
  // takes about eight chunks over the loop.
  const std::int64_t chunk = options.chunk > 0 ? options.chunk : std::max<std::int64_t>(1, n / (available * 8));
  struct Shared {
    std::atomic<std::int64_t> next{0};
    std::atomic<bool> failed{false};
    std::mutex mutex;
    std::condition_variable done;
    std::int64_t active = 0;
    std::int64_t failed_at = -1;
    bool has_error = false;
    std::string error_text;
    OrderedOutput::Loop output;
  };
  auto shared = std::make_shared<Shared>();
  const bool ordered = options.ordered;
  auto run = [shared, &call, begin, end, chunk, base, ordered] {
    while (!shared->failed.load(std::memory_order_relaxed)) {
      if (pluss::msharp::stop_requested_flag().load(std::memory_order_relaxed)) {  // the user stopped the cell: take no more iterations
        shared->failed.store(true, std::memory_order_relaxed);
        break;
      }
      const std::int64_t first = begin + shared->next.fetch_add(chunk, std::memory_order_relaxed);
      if (first >= end) break;
      const std::int64_t last = std::min(end, first + chunk);
      OrderedOutput::Chunk text{&shared->output, (first - begin) / chunk, {}};
      if (ordered) OrderedOutput::instance().begin_chunk(text);
      for (std::int64_t i = first; i < last; ++i) {
        if (pluss::msharp::stop_requested_flag().load(std::memory_order_relaxed)) {  // looked at between iterations, not only between chunks
          shared->failed.store(true, std::memory_order_relaxed);
          break;
        }
        try {
          call(i, base);
        } catch (...) {
          std::lock_guard<std::mutex> lock(shared->mutex);
          if (!shared->has_error || i < shared->failed_at) {
            shared->has_error = true;
            shared->error_text = handled_text();
            shared->failed_at = i;
          }
          shared->failed.store(true, std::memory_order_relaxed);
          break;
        }
      }
      if (ordered) OrderedOutput::instance().end_chunk(text);
    }
  };
  // A helper counts itself in before it looks for work, so the loop waits for every helper that took iterations; one
  // that starts after all were taken finds none and leaves without touching the body.
  auto helper = [shared, run] {
    {
      std::lock_guard<std::mutex> lock(shared->mutex);
      ++shared->active;
    }
    run();
    {
      std::lock_guard<std::mutex> lock(shared->mutex);
      --shared->active;
    }
    shared->done.notify_all();
  };
  if (ordered) OrderedOutput::instance().begin_loop(shared->output);
  for (std::int64_t t = 1; t < available; ++t) pool.submit(helper);
  {
    WorkerMark mark;  // the calling thread takes iterations too
    run();
  }
  {
    std::unique_lock<std::mutex> lock(shared->mutex);
    shared->done.wait(lock, [&] {
      return shared->active == 0 && (shared->failed.load() || shared->next.load() >= end - begin);
    });
  }
  if (ordered) OrderedOutput::instance().end_loop(shared->output);
  pluss::msharp::check_stop();
  if (shared->has_error) {
    PLUSS_FAIL("parfor: iteration " + std::to_string(shared->failed_at) + " failed: " + shared->error_text);
  }
}

// What the results of a loop become: numbers a Series, series of one shape a stack of them, anything else a vector.
template <class Result>
auto gather(std::vector<std::optional<Result>>& slots) {
  std::vector<Result> results;
  results.reserve(slots.size());
  for (auto& slot : slots) results.push_back(std::move(*slot));
  if constexpr (std::is_arithmetic_v<Result> && !std::is_same_v<Result, bool>) {
    return pluss::make_series(std::move(results));
  } else if constexpr (std::is_same_v<Result, pluss::Series>) {
    if (results.empty()) return pluss::Series(pluss::series::empty({0}));
    const auto shape_text = [](const pluss::Series& s) {
      std::string out = "[";
      for (std::int64_t d = 0; d < s.dim(); ++d) out += (d ? "," : "") + std::to_string(s.size(d));
      return out + "]";
    };
    for (std::size_t i = 1; i < results.size(); ++i)
      PLUSS_CHECK(shape_text(results[i]) == shape_text(results[0]),
                  "parfor: the iterations returned series of different shapes (iteration 0 gave " + shape_text(results[0]) +
                      ", iteration " + std::to_string(i) + " gave " + shape_text(results[i]) +
                      "); to keep them apart, write each into a std::vector inside the loop");
    return pluss::Series(pluss::series::pile(results));
  } else {
    return results;
  }
}

// The kinds of data a loop can run over.
template <class Items>
concept series_items = std::is_same_v<std::remove_cvref_t<Items>, pluss::Series>;
template <class Items>
concept note_items = !series_items<Items> && requires(const std::remove_cvref_t<Items>& note) {
  { note.at(std::int64_t{0}) } -> std::same_as<std::string_view>;
  { note.numel() } -> std::convertible_to<std::int64_t>;
};
template <class Items>
concept range_items = !series_items<Items> && !note_items<Items> && std::ranges::random_access_range<Items> &&
                      std::ranges::sized_range<Items>;
template <class Items>
concept loop_items = series_items<Items> || note_items<Items> || range_items<Items>;

template <class Body>
concept loop_body = !std::is_arithmetic_v<std::remove_cvref_t<Body>>;

template <class Items>
std::int64_t item_count(Items& items) {
  if constexpr (series_items<Items>) {
    PLUSS_CHECK(items.dim() >= 1, "parfor: the series to loop over must have at least one dimension");
    return items.size(0);
  } else if constexpr (note_items<Items>) {
    return items.numel();
  } else {
    return static_cast<std::int64_t>(std::ranges::size(items));
  }
}

// body(element) or body(element, seed), whichever the body takes.
template <class Body, class Element>
decltype(auto) call_element(Body& body, Element&& element, std::uint64_t seed) {
  if constexpr (std::is_invocable_v<Body&, Element, std::uint64_t>) {
    return body(std::forward<Element>(element), seed);
  } else {
    return body(std::forward<Element>(element));
  }
}

template <class Body, class Element>
inline constexpr bool takes_element =
    std::is_invocable_v<Body&, Element> || std::is_invocable_v<Body&, Element, std::uint64_t>;

}  // namespace detail

// How many threads run parallel work (parfor, spawn). The process CPU budget by default.
inline std::int64_t threads() { return detail::TaskPool::instance().size(); }

// Sets how many threads run parallel work. Work already submitted finishes on the new threads.
inline void threads(std::int64_t count) {
  PLUSS_CHECK(count >= 1, "threads: the number of threads must be at least 1, got " + std::to_string(count));
  // Changing it ends the threads and starts new ones, which a thread running parallel work cannot do to itself.
  PLUSS_CHECK(!detail::TaskPool::inside() && !pluss::msharp::parallel_worker_flag(),
              "threads: set the number of threads outside parallel work, not inside a parfor or a spawned task");
  detail::TaskPool::instance().resize(count);
}

// parfor over [begin, end): runs body for every i, many at a time, so the iterations must not depend on one another.
// body takes the index, or the index and that iteration's seed (the same for that index on every run, whatever the
// thread). If the body returns something, the loop returns all of it in index order: a Series for numbers, a stack for
// series of one shape, a std::vector otherwise. The body you pass is the one that runs: an object keeps what it stored.
// An error in one iteration stops those not yet started and is raised here, naming the iteration. A parfor started
// inside parallel work runs its iterations one after another, where it is.
template <detail::loop_body Body>
auto parfor(std::int64_t begin, std::int64_t end, Body&& body, const ParforOptions& options = {}) {
  auto& work = body;
  using Result = std::remove_cvref_t<decltype(detail::call_iteration(work, std::int64_t{}, std::uint64_t{}))>;
  if constexpr (std::is_void_v<Result> || !std::is_move_constructible_v<Result>) {
    detail::run_loop(begin, end, [&](std::int64_t i, std::uint64_t base) { detail::call_iteration(work, i, base); }, options);
  } else {
    std::vector<std::optional<Result>> slots(static_cast<std::size_t>(std::max<std::int64_t>(0, end - begin)));
    detail::run_loop(begin, end, [&](std::int64_t i, std::uint64_t base) {
      slots[static_cast<std::size_t>(i - begin)].emplace(detail::call_iteration(work, i, base));
    }, options);
    return detail::gather(slots);
  }
}

// parfor over 0, 1, ..., n - 1.
template <detail::loop_body Body>
auto parfor(std::int64_t n, Body&& body, const ParforOptions& options = {}) {
  return parfor(std::int64_t{0}, n, body, options);
}

// parfor over data. A Series gives its entries along the first dimension (a number each, for a one-dimensional series
// and a body that takes a number; a Series each otherwise), a Note its texts, a vector or other sequence its elements.
template <detail::loop_items Items, detail::loop_body Body>
auto parfor(Items&& items, Body&& body, const ParforOptions& options = {}) {
  auto& work = body;
  const std::int64_t n = detail::item_count(items);
  if constexpr (detail::series_items<Items>) {
    if constexpr (detail::takes_element<std::remove_reference_t<Body>, pluss::Series>) {
      return parfor(std::int64_t{0}, n, [&](std::int64_t i, std::uint64_t seed) {
        return detail::call_element(work, pluss::Series(items.select(0, i)), seed);
      }, options);
    } else {
      PLUSS_CHECK(items.dim() == 1, "parfor: a body that takes a number needs a one-dimensional series; take a pluss::Series to loop over rows");
      return parfor(std::int64_t{0}, n, [&](std::int64_t i, std::uint64_t seed) {
        return detail::call_element(work, items.select(0, i).template item<double>(), seed);
      }, options);
    }
  } else if constexpr (detail::note_items<Items>) {
    if constexpr (detail::takes_element<std::remove_reference_t<Body>, std::string_view>) {
      return parfor(std::int64_t{0}, n, [&](std::int64_t i, std::uint64_t seed) {
        return detail::call_element(work, items.at(i), seed);
      }, options);
    } else {
      return parfor(std::int64_t{0}, n, [&](std::int64_t i, std::uint64_t seed) {
        return detail::call_element(work, std::string(items.at(i)), seed);
      }, options);
    }
  } else {
    auto first = std::ranges::begin(items);
    return parfor(std::int64_t{0}, n, [&](std::int64_t i, std::uint64_t seed) {
      return detail::call_element(work, first[static_cast<std::ranges::range_difference_t<Items>>(i)], seed);
    }, options);
  }
}

// parfor over a braced list: parfor({0.01, 0.05, 0.1}, body).
template <class T, detail::loop_body Body>
auto parfor(std::initializer_list<T> items, Body&& body, const ParforOptions& options = {}) {
  const std::vector<T> held(items);
  return parfor(held, body, options);
}

// The same loops with the number of workers given as a number: parfor(n, body, 4).
template <detail::loop_body Body, std::integral Workers>
auto parfor(std::int64_t begin, std::int64_t end, Body&& body, Workers workers) {
  return parfor(begin, end, body, ParforOptions{.workers = static_cast<std::int64_t>(workers)});
}
template <detail::loop_body Body, std::integral Workers>
auto parfor(std::int64_t n, Body&& body, Workers workers) {
  return parfor(std::int64_t{0}, n, body, ParforOptions{.workers = static_cast<std::int64_t>(workers)});
}
template <detail::loop_items Items, detail::loop_body Body, std::integral Workers>
auto parfor(Items&& items, Body&& body, Workers workers) {
  return parfor(items, body, ParforOptions{.workers = static_cast<std::int64_t>(workers)});
}
template <class T, detail::loop_body Body, std::integral Workers>
auto parfor(std::initializer_list<T> items, Body&& body, Workers workers) {
  return parfor(items, body, ParforOptions{.workers = static_cast<std::int64_t>(workers)});
}

// parmap is parfor for work that must give results: it refuses a function that returns nothing.
template <detail::loop_body Fn>
auto parmap(std::int64_t n, Fn&& fn, const ParforOptions& options = {}) {
  PLUSS_CHECK(n >= 0, "parmap: n must be 0 or more, got " + std::to_string(n));
  static_assert(!std::is_void_v<decltype(parfor(n, fn, options))>, "parmap: fn must return a value; use parfor for work that returns nothing");
  return parfor(n, fn, options);
}
template <detail::loop_items Items, detail::loop_body Fn>
auto parmap(Items&& items, Fn&& fn, const ParforOptions& options = {}) {
  static_assert(!std::is_void_v<decltype(parfor(items, fn, options))>, "parmap: fn must return a value; use parfor for work that returns nothing");
  return parfor(items, fn, options);
}
template <class T, detail::loop_body Fn>
auto parmap(std::initializer_list<T> items, Fn&& fn, const ParforOptions& options = {}) {
  const std::vector<T> held(items);
  return parmap(held, fn, options);
}
template <detail::loop_body Fn, std::integral Workers>
auto parmap(std::int64_t n, Fn&& fn, Workers workers) {
  return parmap(n, fn, ParforOptions{.workers = static_cast<std::int64_t>(workers)});
}
template <detail::loop_items Items, detail::loop_body Fn, std::integral Workers>
auto parmap(Items&& items, Fn&& fn, Workers workers) {
  return parmap(items, fn, ParforOptions{.workers = static_cast<std::int64_t>(workers)});
}

// A value that a spawned task will produce. get() waits for it (raising the task's error, if it failed); ready() says
// whether it has finished; wait_for(seconds) waits at most that long; cancel() stops a task that has not started.
// Copies share one task.
template <class T>
class Future {
 public:
  Future() = default;

  // The task's value, waiting for it if needed. A task that has not started yet runs here, at once, so a task that
  // waits for another task never waits behind it in the queue.
  T get() const {
    auto& s = state();
    s.run_here();
    std::unique_lock<std::mutex> lock(s.mutex);
    s.finished.wait(lock, [&] { return s.status == Status::Done || s.status == Status::Cancelled; });
    PLUSS_CHECK(s.status != Status::Cancelled, "Future::get: the task was cancelled before it ran");
    if (s.has_error) PLUSS_FAIL("spawn: the task failed: " + s.error_text);
    if constexpr (!std::is_void_v<T>) return *s.value;
  }

  bool ready() const {
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    return s.status == Status::Done || s.status == Status::Cancelled;
  }

  // Waits until the task has finished, or at most `seconds`; says whether it finished.
  bool wait_for(double seconds) const {
    auto& s = state();
    std::unique_lock<std::mutex> lock(s.mutex);
    const auto done = [&] { return s.status == Status::Done || s.status == Status::Cancelled; };
    // Added to the clock's time, a very large span overflows it and the wait returns at once; it means "however long".
    constexpr double century = 100.0 * 365 * 24 * 3600;
    if (seconds >= century) {
      // Inside a task, a task nobody has started runs here: with every thread waiting, it would never start.
      if (detail::TaskPool::inside()) {
        lock.unlock();
        s.run_here();
        lock.lock();
      }
      s.finished.wait(lock, done);
      return true;
    }
    // A timed wait on a condition variable needs a newer runtime library on Windows than some computers have, and a notebook cell
    // is compiled against it as a whole; so a bounded wait looks again every millisecond instead.
    const auto end = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(seconds));
    while (!done()) {
      if (std::chrono::steady_clock::now() >= end) return false;
      lock.unlock();
      detail::nap_ms();
      lock.lock();
    }
    return true;
  }

  // Stops the task if it has not started; says whether it did. A task already running or finished is not touched.
  bool cancel() const {
    auto& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    if (s.status != Status::Queued) return false;
    s.status = Status::Cancelled;
    s.finished.notify_all();
    return true;
  }

  bool valid() const noexcept { return state_ != nullptr; }

 private:
  enum class Status { Queued, Running, Done, Cancelled };
  struct State {
    std::mutex mutex;
    std::condition_variable finished;
    Status status = Status::Queued;
    std::function<T()> work;
    std::optional<std::conditional_t<std::is_void_v<T>, bool, T>> value;
    bool has_error = false;
    std::string error_text;
    bool taken = false;  // next() has handed this one out

    // Runs the task on the calling thread if no thread has started it yet.
    void run_here() {
      {
        std::lock_guard<std::mutex> lock(mutex);
        if (status != Status::Queued) return;
        status = Status::Running;
      }
      execute();
    }

    void execute() {
      bool failed = false;
      std::string failure;
      std::optional<std::conditional_t<std::is_void_v<T>, bool, T>> result;
      {
        detail::WorkerMark mark;
        try {
          if constexpr (std::is_void_v<T>) {
            work();
            result.emplace(true);
          } else {
            result.emplace(work());
          }
        } catch (...) {
          failed = true;
          failure = detail::handled_text();
        }
      }
      {
        std::lock_guard<std::mutex> lock(mutex);
        value = std::move(result);
        has_error = failed;
        error_text = std::move(failure);
        status = Status::Done;
        work = nullptr;
      }
      finished.notify_all();
    }
  };

  State& state() const {
    PLUSS_CHECK(state_ != nullptr, "Future: this future has no task; get one from spawn(...)");
    return *state_;
  }

  std::shared_ptr<State> state_;

  template <class Fn>
  friend auto spawn(Fn fn) -> Future<std::invoke_result_t<Fn&>>;
  template <class U>
  friend std::size_t next(std::vector<Future<U>>& futures);
};

// Runs fn() in the background and returns at once; the Future gives its value when it is ready.
template <class Fn>
auto spawn(Fn fn) -> Future<std::invoke_result_t<Fn&>> {
  using T = std::invoke_result_t<Fn&>;
  Future<T> future;
  future.state_ = std::make_shared<typename Future<T>::State>();
  future.state_->work = std::move(fn);
  auto state = future.state_;
  detail::TaskPool::instance().submit([state] {
    {
      std::lock_guard<std::mutex> lock(state->mutex);
      if (state->status != Future<T>::Status::Queued) return;  // cancelled, or run by a waiting get()
      state->status = Future<T>::Status::Running;
    }
    state->execute();
  });
  return future;
}

// Waits until every future given has finished (or was cancelled).
template <class... Futures>
void wait(const Futures&... futures) {
  (futures.wait_for(std::numeric_limits<double>::infinity()), ...);
}

template <class T>
void wait(const std::vector<Future<T>>& futures) {
  for (const auto& future : futures) future.wait_for(std::numeric_limits<double>::infinity());
}

// The position of a future that has finished and that next() has not given before, waiting for one if none has:
// results are taken in the order they finish. Raises an error when every future was already given.
template <class T>
std::size_t next(std::vector<Future<T>>& futures) {
  while (true) {
    bool left = false;
    for (std::size_t i = 0; i < futures.size(); ++i) {
      auto& s = futures[i].state();
      std::lock_guard<std::mutex> lock(s.mutex);
      if (s.taken) continue;
      left = true;
      if (s.status == Future<T>::Status::Done || s.status == Future<T>::Status::Cancelled) {
        s.taken = true;
        return i;
      }
    }
    PLUSS_CHECK(left, "next: every future has already been given; there is nothing left to wait for");
    // Inside a task, run one nobody has started, for the same reason as in wait().
    if (detail::TaskPool::inside()) {
      for (auto& future : futures) {
        auto& s = future.state();
        {
          std::lock_guard<std::mutex> lock(s.mutex);
          if (s.taken || s.status != Future<T>::Status::Queued) continue;
        }
        s.run_here();
        break;
      }
    }
    detail::nap_ms();
  }
}

}  // namespace pluss::tils

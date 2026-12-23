#include "CodeM/core/SeriesTape.h"

#include "CodeM/core/Errors.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace pluss::codem::series_tape {
namespace {

struct TapeState {
  bool tracks_slope{false};
  bool keep_sensitivity{false};
  bool source_link_released{false};
  std::optional<Series> sensitivity{};
  std::string released_op_name{};
  std::shared_ptr<SourceLink> source_link{};
};

// Keep tape globals alive until process exit to avoid static-destruction-order
// issues when SeriesImpl teardown still calls purge_impl_state.
//
// A Series' record lives on its SeriesImpl (SeriesImpl::tape_slot), created on first use and freed with the impl.
// Reading or writing a record holds the lock of the stripe its Series hashes to: a short critical section that copies
// handles in or out and runs no operation, so two threads on different graphs almost never meet, and two on one shared
// leaf wait only for each other's copy. A lock is never held while taking another, and a record is never used after
// its lock is released, since another thread may prune it. Asking whether a record exists is a pointer load, which is
// what lets a Series with no history be queried and destroyed without a lock.
struct alignas(64) Stripe {
  std::atomic<bool> held{false};
};
constexpr std::size_t kStripes = 256;
Stripe* const g_stripes = new Stripe[kStripes];

class RecordLock {
 public:
  explicit RecordLock(const SeriesImpl* key) noexcept
      : stripe_(g_stripes[(reinterpret_cast<std::uintptr_t>(key) >> 6) * 0x9E3779B97F4A7C15ull >> 56 & (kStripes - 1)]) {
    for (int spins = 0; stripe_.held.exchange(true, std::memory_order_acquire); ++spins) {
      if (spins > 64) std::this_thread::yield();
    }
  }
  ~RecordLock() { stripe_.held.store(false, std::memory_order_release); }
  RecordLock(const RecordLock&) = delete;
  RecordLock& operator=(const RecordLock&) = delete;

 private:
  Stripe& stripe_;
};

// The count of live records, kept in per-thread slots so that creating and freeing records does not make threads
// share a cache line.
struct alignas(64) CountSlot {
  std::atomic<std::int64_t> n{0};
};
constexpr std::size_t kCountSlots = 64;
CountSlot* const g_counts = new CountSlot[kCountSlots];
std::atomic<std::size_t>& g_next_slot = *new std::atomic<std::size_t>(0);
std::atomic<std::int64_t>& count_slot_() noexcept {
  thread_local const std::size_t slot = g_next_slot.fetch_add(1, std::memory_order_relaxed) % kCountSlots;
  return g_counts[slot].n;
}
thread_local int g_pause_depth = 0;
thread_local bool g_grad_mode_enabled = true;
thread_local ReverseDiagnostics g_reverse_diag{};
// The graph node whose reverse rule is running, for SavedOutput.
thread_local const std::shared_ptr<SourceLink>* g_running_link = nullptr;

const SeriesImpl* key_of_(const Series& s) noexcept {
  return s.defined() ? s.unsafe_impl() : nullptr;
}

// Whether the Series has a record right now, without the lock. False is final for a Series this thread alone holds.
bool has_state_(const Series& s) noexcept {
  const auto* key = key_of_(s);
  return key != nullptr && key->tape_slot().load(std::memory_order_acquire) != nullptr;
}

void maybe_prune_locked_(const SeriesImpl* key) {
  if (key == nullptr) return;
  auto* st = static_cast<TapeState*>(key->tape_slot().load(std::memory_order_acquire));
  if (st == nullptr) return;
  if (!st->tracks_slope && !st->keep_sensitivity && !st->sensitivity.has_value() && !st->source_link) {
    key->tape_slot().store(nullptr, std::memory_order_release);
    delete st;
    count_slot_().fetch_sub(1, std::memory_order_relaxed);
  }
}

TapeState* find_locked_(const Series& s) {
  const auto* key = key_of_(s);
  if (key == nullptr) return nullptr;
  return static_cast<TapeState*>(key->tape_slot().load(std::memory_order_acquire));
}

TapeState& ensure_locked_(const Series& s) {
  const auto* key = key_of_(s);
  PLUSS_CHECK(key != nullptr, "series_tape: expected defined Series");
  if (auto* st = static_cast<TapeState*>(key->tape_slot().load(std::memory_order_acquire))) return *st;
  auto* fresh = new TapeState();
  count_slot_().fetch_add(1, std::memory_order_relaxed);
  key->tape_slot().store(fresh, std::memory_order_release);
  return *fresh;
}

std::shared_ptr<SourceLink> source_link_copy_(const Series& s) {
  if (!has_state_(s)) return nullptr;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  return st ? st->source_link : nullptr;
}

struct NodeSnapshot {
  std::optional<Series> sens;
  std::shared_ptr<SourceLink> link;
  bool keep{false};
};

// One lock and one hash lookup for everything the reverse sweep needs from a node.
NodeSnapshot snapshot_(const Series& s) {
  NodeSnapshot out;
  if (!has_state_(s)) return out;
  RecordLock lk(key_of_(s));
  if (auto* st = find_locked_(s)) {
    out.sens = st->sensitivity;
    out.link = st->source_link;
    out.keep = st->keep_sensitivity;
  }
  return out;
}

std::optional<Series> sensitivity_copy_(const Series& s) {
  if (!has_state_(s)) return std::nullopt;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  return st ? st->sensitivity : std::nullopt;
}

// One node of the reverse sweep. `series` points at the Series the graph holds (the caller's loss, or a parent held by a
// consumer's link); `link` keeps that consumer's link, and with it every Series it points at, alive until the sweep
// is done even when the sweep releases the links of visited nodes.
struct TopoNode {
  const Series* series;
  std::shared_ptr<SourceLink> link;
};

void topo_visit_(const Series& s,
                 std::unordered_set<const SeriesImpl*>& seen,
                 std::vector<TopoNode>& out) {
  const auto* key = key_of_(s);
  if (key == nullptr) return;
  if (!seen.insert(key).second) return;

  auto link = source_link_copy_(s);
  if (link) {
    for (const auto& p : link->parents) {
      topo_visit_(p, seen, out);
    }
  }
  out.push_back(TopoNode{&s, std::move(link)});
}

bool same_shape_(const Series& a, const Series& b) {
  const auto as = a.sizes();
  const auto bs = b.sizes();
  if (as.size() != bs.size()) return false;
  for (std::size_t i = 0; i < as.size(); ++i) {
    if (as[i] != bs[i]) return false;
  }
  return true;
}

bool compatible_shape_or_scalar_(const Series& ref, const Series& value) {
  if (same_shape_(ref, value)) return true;
  return ref.numel() == 1 && value.numel() == 1;
}

bool has_non_finite_(const Series& x) {
  const ScalarType tally_dtype =
      (x.platform() == Platform::MPS) ? ScalarType::Float32 : ScalarType::Float64;
  const Series non_finite = x.isfinite().logical_not().to(tally_dtype);
  return non_finite.sum().to(Platform::CPU, ScalarType::Float64).item<double>() > 0.0;
}

std::string op_name_of_(const std::shared_ptr<SourceLink>& link) {
  if (!link) return "unknown";
  if (link->op_name.empty()) return "unknown";
  return link->op_name;
}

std::string captured_at_of_(const std::shared_ptr<SourceLink>& link) {
  if (!link) return "unknown";
  if (link->capture_file == nullptr || *link->capture_file == '\0') return "unknown";
  std::ostringstream oss;
  oss << link->capture_file;
  if (link->capture_line != 0) {
    oss << ":" << link->capture_line;
  }
  if (link->capture_function != nullptr && *link->capture_function != '\0') {
    oss << " (" << link->capture_function << ")";
  }
  return oss.str();
}

} // namespace

PauseRecording::PauseRecording() { ++g_pause_depth; }
PauseRecording::~PauseRecording() { --g_pause_depth; }

bool grad_mode_enabled() noexcept { return g_grad_mode_enabled; }

void set_grad_mode_enabled(bool enabled) noexcept { g_grad_mode_enabled = enabled; }

DisableGrad::DisableGrad() noexcept : previous_(grad_mode_enabled()) {
  set_grad_mode_enabled(false);
}

DisableGrad::~DisableGrad() { set_grad_mode_enabled(previous_); }

void set_reverse_diagnostics(bool enabled, bool check_non_finite) noexcept {
  g_reverse_diag.enabled = enabled;
  g_reverse_diag.check_non_finite = check_non_finite;
}

ReverseDiagnostics reverse_diagnostics() noexcept { return g_reverse_diag; }

ReverseDiagnosticsScope::ReverseDiagnosticsScope(bool check_non_finite) noexcept
    : previous_(reverse_diagnostics()) {
  set_reverse_diagnostics(true, check_non_finite);
}

ReverseDiagnosticsScope::~ReverseDiagnosticsScope() {
  set_reverse_diagnostics(previous_.enabled, previous_.check_non_finite);
}

bool recording_enabled() noexcept { return g_pause_depth == 0 && g_grad_mode_enabled; }

bool tracks_slope(const Series& s) {
  if (!has_state_(s)) return false;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  return st ? st->tracks_slope : false;
}

void set_tracks_slope(const Series& s, bool enabled) {
  if (!s.defined()) return;
  if (!enabled && !has_state_(s)) return;  // nothing recorded, nothing to turn off
  // What the record gives up is freed after the lock is released.
  std::optional<Series> old_sensitivity;
  std::shared_ptr<SourceLink> old_link;
  RecordLock lk(key_of_(s));
  auto& st = ensure_locked_(s);
  st.tracks_slope = enabled;
  old_sensitivity = std::move(st.sensitivity);
  st.sensitivity.reset();
  if (!enabled) {
    old_link = std::move(st.source_link);
    st.source_link.reset();
    st.source_link_released = false;
    st.released_op_name.clear();
  }
  maybe_prune_locked_(key_of_(s));
}

bool keeps_sensitivity(const Series& s) {
  if (!has_state_(s)) return false;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  return st ? st->keep_sensitivity : false;
}

void set_keep_sensitivity(const Series& s, bool keep) {
  if (!s.defined()) return;
  if (!keep && !has_state_(s)) return;
  RecordLock lk(key_of_(s));
  auto& st = ensure_locked_(s);
  st.keep_sensitivity = keep;
  maybe_prune_locked_(key_of_(s));
}

bool is_leaf(const Series& s) {
  if (!has_state_(s)) return true;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  if (!st) return true;
  return !st->source_link;
}

std::optional<SourceInfo> source_info(const Series& s) {
  auto link = source_link_copy_(s);
  if (!link) return std::nullopt;
  SourceInfo info{};
  info.op_name = link->op_name;
  info.parent_count = link->parents.size();
  info.capture_file = link->capture_file ? link->capture_file : "";
  info.capture_function = link->capture_function ? link->capture_function : "";
  info.capture_line = link->capture_line;
  return info;
}

std::shared_ptr<SourceLink> source_link(const Series& s) { return source_link_copy_(s); }

void bind_source_link(
    const Series& s,
    std::shared_ptr<SourceLink> link,
    const std::source_location& loc) {
  if (!s.defined()) return;
  if (link && link->capture_file == nullptr) {
    link->capture_file = loc.file_name();
    link->capture_function = loc.function_name();
    link->capture_line = loc.line();
  }
  if (link && link->parent_versions.empty()) {
    link->parent_versions.reserve(link->parents.size());
    for (const auto& p : link->parents) {
      link->parent_versions.push_back(p.defined() ? p.storage().version() : 0);
    }
  }
  if (link) {
    link->output_version = s.storage().version();
  }
  std::optional<Series> old_sensitivity;
  std::shared_ptr<SourceLink> old_link;
  RecordLock lk(key_of_(s));
  auto& st = ensure_locked_(s);
  st.tracks_slope = true;
  old_sensitivity = std::move(st.sensitivity);
  st.sensitivity.reset();
  st.source_link_released = false;
  st.released_op_name.clear();
  old_link = std::move(st.source_link);
  st.source_link = std::move(link);
}

void bind_alias_link(
    const Series& s,
    std::shared_ptr<SourceLink> link,
    const std::source_location& loc) {
  if (!s.defined()) return;
  if (link && link->capture_file == nullptr) {
    link->capture_file = loc.file_name();
    link->capture_function = loc.function_name();
    link->capture_line = loc.line();
  }
  if (link && link->parent_versions.empty()) {
    link->parent_versions.reserve(link->parents.size());
    for (const auto& p : link->parents) {
      link->parent_versions.push_back(p.defined() ? p.storage().version() : 0);
    }
  }
  if (link) {
    link->output_version = s.storage().version();
  }
  std::shared_ptr<SourceLink> old_link;
  RecordLock lk(key_of_(s));
  auto& st = ensure_locked_(s);
  st.source_link_released = false;
  st.released_op_name.clear();
  old_link = std::move(st.source_link);
  st.source_link = std::move(link);
}

void clear_source_link(const Series& s) {
  if (!has_state_(s)) return;
  std::shared_ptr<SourceLink> old_link;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  if (!st) return;
  if (st->source_link) {
    st->source_link_released = true;
    st->released_op_name = st->source_link->op_name;
  }
  old_link = std::move(st->source_link);
  st->source_link.reset();
  maybe_prune_locked_(key_of_(s));
}

void clear_sensitivity(const Series& s) {
  if (!has_state_(s)) return;
  std::optional<Series> old_sensitivity;
  RecordLock lk(key_of_(s));
  auto* st = find_locked_(s);
  if (!st) return;
  old_sensitivity = std::move(st->sensitivity);
  st->sensitivity.reset();
  maybe_prune_locked_(key_of_(s));
}

// Adds to the node's sensitivity as `current + sens`, in the order the calls arrive. The addition is an operation and
// may record on the tape, so it runs with no lock held: the record is read, the sum made, and the record written back
// if no other thread changed it meanwhile, and otherwise the sum is made again from what that thread left.
void accumulate_sensitivity(const Series& s, const Series& sens) {
  if (!s.defined()) return;
  const auto* key = key_of_(s);
  for (;;) {
    std::optional<Series> current;
    {
      RecordLock lk(key);
      auto& st = ensure_locked_(s);
      if (!st.tracks_slope) return;
      if (!st.sensitivity.has_value()) {
        st.sensitivity = sens;
        return;
      }
      current = st.sensitivity;
    }
    Series next = current->add(sens);
    {
      RecordLock lk(key);
      auto& st = ensure_locked_(s);
      if (!st.tracks_slope) return;
      if (st.sensitivity.has_value() && st.sensitivity->unsafe_impl() == current->unsafe_impl()) {
        st.sensitivity = std::move(next);
        return;
      }
      if (!st.sensitivity.has_value()) {
        st.sensitivity = sens;
        return;
      }
    }
  }
}

std::optional<Series> sensitivity(const Series& s) { return sensitivity_copy_(s); }

Series sensitivity_or_zeros(const Series& s) {
  auto sens = sensitivity_copy_(s);
  if (sens.has_value()) return *sens;
  return pluss::codem::factory::zeros(s.sizes(), s.scalar_type()).to(s.platform());
}

void prepare_tracked_leaves(std::span<Series* const> leaves) {
  if (leaves.empty()) return;
  for (Series* leaf : leaves) {
    if (leaf == nullptr || !leaf->defined()) continue;
    std::optional<Series> old_sensitivity;
    RecordLock lk(key_of_(*leaf));
    auto& st = ensure_locked_(*leaf);
    st.tracks_slope = true;
    old_sensitivity = std::move(st.sensitivity);
    st.sensitivity.reset();
  }
}

void backpropagate(const Series& loss,
                   const std::optional<Series>& seed,
                   const BackpropOptions& options) {
  PLUSS_CHECK(loss.defined(), "series_tape::backpropagate: expected defined loss");

  {
    RecordLock lk(key_of_(loss));
    auto* root_state = find_locked_(loss);

    // Torch-consistent entry guard: a reverse pass needs the objective to be
    // connected to the tape. A Series that neither tracks slope nor carries a
    // source link has no derivative to propagate -- it is a constant, or the
    // result of only non-differentiable ops (argsort, sort/topk indices,
    // argmax/argmin, comparisons, integer casts, nonzero, ...). Silently
    // returning a zero sensitivity buffer hides a training loop that learns
    // nothing, so raise instead.
    if (root_state == nullptr ||
        (!root_state->tracks_slope && !root_state->source_link)) {
      throw_error(
          "series_tape::backpropagate: objective does not track slope and has "
          "no source link; nothing to differentiate (a constant, or built only "
          "from non-differentiable ops)");
    }

    if (root_state && !root_state->source_link && root_state->source_link_released) {
      std::ostringstream oss;
      oss << "series_tape::backpropagate: graph links for this objective were released by a prior one-shot reverse pass";
      if (!root_state->released_op_name.empty()) {
        oss << " [op=" << root_state->released_op_name << "]";
      }
      oss << "; run with keep_graph=true for reusable reverse passes";
      throw_error(oss.str());
    }
  }

  std::vector<TopoNode> topo;
  std::unordered_set<const SeriesImpl*> seen;
  seen.reserve(1024);
  topo_visit_(loss, seen, topo);

  if (options.reset_sensitivity_before_run) {
    for (const auto& n : topo) {
      clear_sensitivity(*n.series);
    }
  } else {
    // Root sensitivity should not implicitly accumulate across passes unless
    // explicitly retained; clear stale root seed before re-seeding this run.
    if (!keeps_sensitivity(loss)) {
      clear_sensitivity(loss);
    }
  }

  const ReverseDiagnostics diagnostics = reverse_diagnostics();

  std::optional<Series> root_sens;
  if (seed.has_value()) {
    PLUSS_CHECK(seed->defined(), "series_tape::backpropagate: seed must be defined");
    PLUSS_CHECK(
        seed->platform() == loss.platform(),
        "series_tape::backpropagate: seed/platform mismatch with loss");
    PLUSS_CHECK(
        compatible_shape_or_scalar_(loss, *seed),
        "series_tape::backpropagate: seed shape must match loss shape (or both scalar-numel)");
    root_sens = (seed->scalar_type() == loss.scalar_type()) ? *seed : seed->to(loss.scalar_type());
  } else {
    PLUSS_CHECK(loss.numel() == 1,
                "series_tape::backpropagate: non-scalar output requires explicit seed");
    root_sens = pluss::codem::factory::ones(loss.sizes(), loss.scalar_type()).to(loss.platform());
  }
  if (diagnostics.enabled && diagnostics.check_non_finite && has_non_finite_(*root_sens)) {
    throw_error("series_tape::backpropagate: non-finite root sensitivity detected");
  }
  accumulate_sensitivity(loss, *root_sens);

  std::optional<PauseRecording> no_record;
  if (!options.record_propagation) {
    no_record.emplace();
  }
  const auto* root_key = key_of_(loss);
  std::size_t visited_nodes = 0;
  for (auto it = topo.rbegin(); it != topo.rend(); ++it) {
    ++visited_nodes;
    const Series& cur = *it->series;
    auto snap = snapshot_(cur);
    auto& sens = snap.sens;
    auto& link = snap.link;
    if (!sens.has_value() || !link || !link->propagate) {
      continue;
    }
    if (diagnostics.enabled && diagnostics.check_non_finite && has_non_finite_(*sens)) {
      std::ostringstream oss;
      oss << "series_tape::backpropagate: non-finite sensitivity detected before propagate at traversal step "
          << visited_nodes << " [op=" << op_name_of_(link)
          << ", captured_at=" << captured_at_of_(link) << "]";
      throw_error(oss.str());
    }
    PLUSS_CHECK(
        compatible_shape_or_scalar_(cur, *sens),
        "series_tape::backpropagate: internal sensitivity shape mismatch for node");
    if (options.record_propagation &&
        link->higher_order_support == HigherOrderSupport::Unsupported) {
      throw_error(
          std::string("series_tape::backpropagate: operation '") +
          op_name_of_(link) +
          "' has a first-order reverse rule that is not certified as tape-traceable; "
          "higher-order differentiation is rejected rather than returning an unreliable value");
    }
    PLUSS_CHECK(
        cur.storage().version() == link->output_version,
        std::string("series_tape::backpropagate: captured output Series was modified after graph capture [op=") +
            op_name_of_(link) + ", captured_at=" + captured_at_of_(link) + "]");
    if (!link->parent_versions.empty()) {
      PLUSS_CHECK(
          link->parent_versions.size() == link->parents.size(),
          "series_tape::backpropagate: saved parent version metadata mismatch");
      const auto& guarded = link->parent_data_guarded;
      for (std::size_t i = 0; i < link->parents.size(); ++i) {
        const auto& p = link->parents[i];
        if (!p.defined()) continue;
        if (i < guarded.size() && !guarded[i]) continue;  // graph edge only, data not read
        PLUSS_CHECK(
            p.storage().version() == link->parent_versions[i],
            std::string("series_tape::backpropagate: saved Series was modified after graph capture [op=") +
                op_name_of_(link) + ", captured_at=" + captured_at_of_(link) + "]");
      }
    }
    try {
      struct Running {
        const std::shared_ptr<SourceLink>* before = g_running_link;
        ~Running() { g_running_link = before; }
      } running;
      g_running_link = &link;
      link->propagate(*sens);
    } catch (const std::exception& e) {
      std::ostringstream oss;
      oss << "series_tape::backpropagate: propagate failed at traversal step "
          << visited_nodes
          << " (op=" << op_name_of_(link)
          << ", captured_at=" << captured_at_of_(link)
          << ", parents=" << link->parents.size() << "): " << e.what();
      throw_error(oss.str());
    } catch (...) {
      std::ostringstream oss;
      oss << "series_tape::backpropagate: propagate failed with unknown exception at traversal step "
          << visited_nodes
          << " (op=" << op_name_of_(link)
          << ", captured_at=" << captured_at_of_(link)
          << ", parents=" << link->parents.size() << ")";
      throw_error(oss.str());
    }
    if (diagnostics.enabled && diagnostics.check_non_finite) {
      for (std::size_t i = 0; i < link->parents.size(); ++i) {
        const auto& parent = link->parents[i];
        auto parent_sens = sensitivity_copy_(parent);
        if (parent_sens.has_value() && has_non_finite_(*parent_sens)) {
          std::ostringstream oss;
          oss << "series_tape::backpropagate: non-finite sensitivity detected after propagate at traversal step "
              << visited_nodes << " for parent index " << i
              << " [op=" << op_name_of_(link)
              << ", captured_at=" << captured_at_of_(link) << "]";
          throw_error(oss.str());
        }
      }
    }

    if (!snap.keep && key_of_(cur) != root_key) {
      clear_sensitivity(cur);
    }
  }

  if (!options.keep_source_links) {
    for (const auto& n : topo) {
      clear_source_link(*n.series);
    }
  }
}

Series separate(const Series& s) {
  if (!s.defined()) return s;
  std::vector<std::int64_t> sizes(s.sizes().begin(), s.sizes().end());
  std::vector<std::int64_t> strides(s.strides().begin(), s.strides().end());
  Series out = pluss::codem::factory::from_storage(
      s.storage(),
      s.storage_offset() / std::max<std::int64_t>(1, s.itemsize()),
      sizes,
      strides,
      s.scalar_type(),
      s.platform());
  set_tracks_slope(out, false);
  set_keep_sensitivity(out, false);
  clear_source_link(out);
  clear_sensitivity(out);
  return out;
}

void purge_impl_state(const SeriesImpl* impl) {
  if (impl == nullptr) return;
  // Dropping a node frees the Series its rule holds, which brings their own purges here. They are queued instead of
  // nested, so that a graph of any depth is freed without using up the stack.
  auto* record = static_cast<TapeState*>(impl->tape_slot().exchange(nullptr, std::memory_order_acq_rel));
  if (record == nullptr) return;
  thread_local std::vector<TapeState>* queue = nullptr;
  std::vector<TapeState> pending;
  (queue ? *queue : pending).push_back(std::move(*record));
  delete record;
  count_slot_().fetch_sub(1, std::memory_order_relaxed);
  if (queue) return;
  queue = &pending;
  while (!pending.empty()) {
    const TapeState dead = std::move(pending.back());
    pending.pop_back();
  }
  queue = nullptr;
}

SavedOutput::SavedOutput(const Series& out) : values_(separate(out)) {}

SavedOutput::operator Series() const {
  if (!g_running_link || !recording_enabled()) return values_;
  Series again = separate(values_);
  RecordLock lk(key_of_(again));
  TapeState& state = ensure_locked_(again);
  state.tracks_slope = true;
  state.source_link = *g_running_link;
  return again;
}

std::size_t live_states() noexcept {
  std::int64_t total = 0;
  for (std::size_t i = 0; i < kCountSlots; ++i) total += g_counts[i].n.load(std::memory_order_relaxed);
  return total > 0 ? static_cast<std::size_t>(total) : 0;
}

} // namespace pluss::codem::series_tape

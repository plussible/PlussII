#pragma once

// Data-parallel training on one machine: several replicas of a model each take a shard of every batch, their gradients
// are combined, and one optimizer step on the primary model keeps all replicas identical.
//
//   split    cuts a batch into shards along its first dimension.
//   average  combines the gradients of several replicas into one set, weighted by shard size.
//   total    the same without the division, for losses that are sums over rows.
//   DataParallel  runs the whole step: shards, one replica per shard in parallel, combine, step, copy back.
//
// Replicas are ordinary modules built by the caller with the same architecture; DataParallel never builds them. Every
// replica must live on the primary's platform and hold the primary's type: a gradient is never moved to the host to
// be combined. On CUDA each replica may live on its own device (replica r on cuda r, say): its shard is moved there,
// its work runs inside a pluss::cuda::DeviceGuard for it, and the gradients come to the primary's device over the peer
// link, where they are combined and the optimizer steps.

#include "NodeK/NN/modules/Module.h"
#include "NodeK/NN/modules/loss/Loss.h"
#include "NodeK/NN/optim/optim_base.h"
#include "pluss/tils/kit/parallel.h"

#include <cstdint>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pluss::ai::nn::parallel {

// What happens to the buffers of a model (the running statistics of a batch normalization layer): each replica
// updates its own from its own shard, so they differ after a step.
enum class BufferPolicy : std::uint8_t {
  Refuse = 0,   // a model with buffers is not accepted: its result would depend on how a batch is cut
  Primary = 1,  // the primary's buffers are copied to every replica; the others' updates are dropped
  Average = 2,  // the buffers of all replicas are averaged by shard size, and the average goes to every replica
};

// How the gradients of replicas on different CUDA devices come together. Both give the same sums up to rounding.
enum class Reduce : std::uint8_t {
  Peer = 0,  // each replica's gradients are copied to the primary's device, over the peer link, and added there
  Collective = 1,  // an all-reduce across the devices; an error when the collective library cannot be loaded
  Auto = 2,  // Collective when it can be loaded and every replica has a device of its own, else Peer
};

// How the rows of a batch are shared among the replicas. The gradients are combined by shard size either way, so the
// step does not change with the choice, only the time it takes.
enum class Shards : std::uint8_t {
  Equal = 0,  // row counts differ by at most one
  Speed = 1,  // proportional to the speed of each replica's device times the share of its memory that is free
  Given = 2,  // proportional to DataParallelOptions::weights
};

struct DataParallelOptions {
  Reduce reduce = Reduce::Peer;
  Shards shards = Shards::Equal;
  std::vector<double> weights;  // one positive number per replica, read when shards is Given
  BufferPolicy buffers = BufferPolicy::Refuse;
  // How a shard's loss was reduced over its rows, which fixes the weight of a shard in the combined gradient: Mean
  // weighs a shard by its share of the rows, Sum counts every shard once. None is refused.
  LossReduction reduction = LossReduction::Mean;
  std::int64_t workers = 0;  // at most this many replicas at once; 0: all of threads()
};

// One replica's loss on its shard: `replica` counts from 0 (0 is the primary), `shard` holds the tensors of the batch
// cut for that replica, in the order they were given to step().
using ShardLoss = std::function<Series(std::int64_t replica, const std::vector<Series>& shard)>;

// Cuts `batch` along dimension 0 into one shard per weight, with row counts proportional to the weights, every shard
// holding at least one row and the counts adding up to the rows of the batch.
inline std::vector<Series> split(const Series& batch, const std::vector<double>& weights) {
  PLUSS_CHECK(batch.defined() && batch.dim() >= 1, "pluss::nn::parallel::split: the batch must have at least one dimension");
  const std::int64_t parts = static_cast<std::int64_t>(weights.size());
  PLUSS_CHECK(parts >= 1, "pluss::nn::parallel::split: at least one weight is needed");
  double sum = 0.0;
  for (double w : weights) {
    PLUSS_CHECK(w > 0.0 && std::isfinite(w), "pluss::nn::parallel::split: every weight must be positive and finite");
    sum += w;
  }
  const std::int64_t rows = batch.sizes()[0];
  PLUSS_CHECK(rows >= parts,
              "pluss::nn::parallel::split: " + std::to_string(rows) + " rows cannot fill " + std::to_string(parts) +
                  " shards: a shard would be empty");
  // One row each, then the rest by the largest remainder of the proportional shares.
  std::vector<std::int64_t> count(static_cast<std::size_t>(parts), 1);
  const std::int64_t rest = rows - parts;
  std::vector<double> share(static_cast<std::size_t>(parts));
  std::int64_t given = 0;
  for (std::int64_t i = 0; i < parts; ++i) {
    const double exact = static_cast<double>(rest) * weights[static_cast<std::size_t>(i)] / sum;
    const auto whole = static_cast<std::int64_t>(std::floor(exact));
    count[static_cast<std::size_t>(i)] += whole;
    share[static_cast<std::size_t>(i)] = exact - static_cast<double>(whole);
    given += whole;
  }
  std::vector<std::size_t> order(static_cast<std::size_t>(parts));
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return share[a] > share[b]; });
  for (std::int64_t k = 0; k < rest - given; ++k) ++count[order[static_cast<std::size_t>(k)]];
  std::vector<Series> shards;
  shards.reserve(static_cast<std::size_t>(parts));
  std::int64_t at = 0;
  for (std::int64_t i = 0; i < parts; ++i) {
    shards.push_back(batch.slice(0, at, at + count[static_cast<std::size_t>(i)]));
    at += count[static_cast<std::size_t>(i)];
  }
  return shards;
}

namespace detail {

inline Series scalar_like(double value, const Series& like) {
  return pluss::make_series(value, Config{}.with_dtype(like.scalar_type()).with_platform(like.platform()));
}

// Holds the device of a CUDA Series for a scope; does nothing for any other.
inline std::optional<pluss::cuda::DeviceGuard> guard_for(const Series& on) {
  if (on.defined() && on.platform() == pluss::pCUDA) return std::optional<pluss::cuda::DeviceGuard>(std::in_place, on.device_index());
  return std::nullopt;
}

// `value` where `like` lives: the same Series when it already is there, a copy over the peer link when only the device
// differs.
inline Series place_like(const Series& value, const Series& like) {
  if (value.platform() == pluss::pCUDA && like.platform() == pluss::pCUDA && value.device_index() != like.device_index()) {
    return value.to(pluss::pCUDA, like.device_index());
  }
  return value;
}

}  // namespace detail

// Cuts `batch` along dimension 0 into `parts` shards whose row counts differ by at most one, the larger first.
inline std::vector<Series> split(const Series& batch, std::int64_t parts) {
  PLUSS_CHECK(batch.defined() && batch.dim() >= 1, "pluss::nn::parallel::split: the batch must have at least one dimension");
  PLUSS_CHECK(parts >= 1, "pluss::nn::parallel::split: parts must be at least 1, got " + std::to_string(parts));
  const std::int64_t rows = batch.sizes()[0];
  PLUSS_CHECK(rows >= parts,
              "pluss::nn::parallel::split: " + std::to_string(rows) + " rows cannot fill " + std::to_string(parts) +
                  " shards: a shard would be empty");
  std::vector<Series> shards;
  shards.reserve(static_cast<std::size_t>(parts));
  const std::int64_t base = rows / parts;
  const std::int64_t extra = rows % parts;
  std::int64_t at = 0;
  for (std::int64_t i = 0; i < parts; ++i) {
    const std::int64_t count = base + (i < extra ? 1 : 0);
    shards.push_back(batch.slice(0, at, at + count));
    at += count;
  }
  return shards;
}

namespace detail {

// Replicas on distinct CUDA devices hand over their gradients as one flat buffer each, so a step moves a few large blocks
// between devices instead of one small copy per parameter. Answers nothing when the packs are not all defined, of one
// type, and on CUDA, in which case the gradients are combined one by one.
inline std::optional<std::vector<Series>> combine_packed_(const std::vector<std::vector<Series>>& packs,
                                                          const std::vector<double>& weights, std::size_t count) {
  if (packs.size() < 2 || count < 2) return std::nullopt;
  const Series& first = packs.front().front();
  if (!first.defined() || first.platform() != pluss::pCUDA) return std::nullopt;
  bool distinct = false;
  for (const auto& pack : packs) {
    for (const auto& g : pack) {
      if (!g.defined() || g.platform() != pluss::pCUDA || g.scalar_type() != first.scalar_type()) return std::nullopt;
      if (g.device_index() != pack.front().device_index()) return std::nullopt;
    }
    distinct = distinct || pack.front().device_index() != first.device_index();
  }
  if (!distinct) return std::nullopt;
  for (std::size_t k = 0; k < count; ++k) {
    for (const auto& pack : packs) {
      if (pack[k].sizes() != packs.front()[k].sizes()) return std::nullopt;
    }
  }
  Series sum = pluss::series::undefined();
  for (std::size_t i = 0; i < packs.size(); ++i) {
    const auto on_device = guard_for(packs[i].front());
    std::vector<Series> rest;
    rest.reserve(count - 1);
    for (std::size_t k = 1; k < count; ++k) rest.push_back(packs[i][k].detach().contiguous().reshape({-1}));
    const Series flat = packs[i].front().detach().contiguous().reshape({-1}).unite(rest, 0, true);
    const Series weighted = flat.mul(scalar_like(weights[i], flat));
    if (!sum.defined()) {
      sum = weighted;
      continue;
    }
    // The sum is made on the first pack's device.
    const auto on_home = guard_for(first);
    sum = sum.add(place_like(weighted, first));
  }
  std::vector<Series> out;
  out.reserve(count);
  const auto on_home = guard_for(first);
  std::int64_t at = 0;
  for (std::size_t k = 0; k < count; ++k) {
    const std::int64_t n = packs.front()[k].numel();
    out.push_back(sum.slice(0, at, at + n).contiguous().reshape(packs.front()[k].sizes()));
    at += n;
  }
  return out;
}

// sum_i weights[i] * packs[i][k], for every k, adding in replica order so the result does not depend on how many
// threads produced the packs. A gradient that is undefined in a pack counts as zero there.
inline std::vector<Series> combine(const std::vector<std::vector<Series>>& packs, const std::vector<double>& weights,
                                   const char* who) {
  const std::string name = std::string("pluss::nn::parallel::") + who;
  PLUSS_CHECK(!packs.empty(), name + ": there are no gradient packs to combine");
  PLUSS_CHECK(weights.size() == packs.size(),
              name + ": " + std::to_string(weights.size()) + " weights for " + std::to_string(packs.size()) + " packs");
  const std::size_t count = packs.front().size();
  // The sums are made on the device of the first pack (the primary's); the other packs come to it.
  for (std::size_t i = 0; i < packs.size(); ++i) {
    PLUSS_CHECK(packs[i].size() == count, name + ": pack " + std::to_string(i) + " holds " + std::to_string(packs[i].size()) +
                                              " gradients but pack 0 holds " + std::to_string(count));
  }
  if (auto packed = combine_packed_(packs, weights, count)) return std::move(*packed);
  std::vector<Series> out;
  out.reserve(count);
  for (std::size_t k = 0; k < count; ++k) {
    Series sum = pluss::series::undefined();
    Series home = pluss::series::undefined();  // the first gradient of the position: where the sum is made
    for (std::size_t i = 0; i < packs.size(); ++i) if (packs[i][k].defined()) { home = packs[i][k]; break; }
    const auto on_home = guard_for(home);
    for (std::size_t i = 0; i < packs.size(); ++i) {
      const Series g = place_like(packs[i][k], home);
      if (!g.defined()) continue;
      PLUSS_CHECK(!sum.defined() || (g.sizes() == sum.sizes() && g.platform() == sum.platform() &&
                                     g.scalar_type() == sum.scalar_type()),
                  name + ": gradient " + std::to_string(k) + " of pack " + std::to_string(i) +
                      " differs in shape, platform or type from the same gradient of an earlier pack");
      const Series part = g.detach().mul(scalar_like(weights[i], g));
      sum = sum.defined() ? sum.add(part) : part;
    }
    out.push_back(std::move(sum));
  }
  return out;
}

}  // namespace detail

// The weighted mean of the packs: weights[i] / sum(weights) for pack i. No weights: every pack counts equally.
inline std::vector<Series> average(const std::vector<std::vector<Series>>& packs, const std::vector<double>& weights = {}) {
  std::vector<double> w = weights.empty() ? std::vector<double>(packs.size(), 1.0) : weights;
  double sum = 0.0;
  for (const double x : w) {
    PLUSS_CHECK(x > 0.0 && std::isfinite(x), "pluss::nn::parallel::average: every weight must be positive and finite");
    sum += x;
  }
  PLUSS_CHECK(w.size() == packs.size(),
              "pluss::nn::parallel::average: " + std::to_string(w.size()) + " weights for " + std::to_string(packs.size()) +
                  " packs");
  for (double& x : w) x /= sum;
  return detail::combine(packs, w, "average");
}

// The sum of the packs.
inline std::vector<Series> total(const std::vector<std::vector<Series>>& packs) {
  return detail::combine(packs, std::vector<double>(packs.size(), 1.0), "total");
}

class DataParallel {
 public:
  // replicas[0] is the primary: the optimizer must have been built on its parameters. The others get its values.
  DataParallel(std::vector<Module*> replicas, optim::Optimizer& optimizer, DataParallelOptions options = {})
      : replicas_(std::move(replicas)), optimizer_(&optimizer), options_(options) {
    PLUSS_CHECK(!replicas_.empty(), "pluss::nn::parallel::DataParallel: at least one replica is needed");
    PLUSS_CHECK(options_.workers >= 0, "pluss::nn::parallel::DataParallel: workers must be 0 (all threads) or more");
    for (std::size_t i = 0; i < replicas_.size(); ++i) {
      PLUSS_CHECK(replicas_[i] != nullptr, "pluss::nn::parallel::DataParallel: replica " + std::to_string(i) + " is empty");
    }
    check_replicas_();
    sync();
  }

  // One optimizer for each replica, each built on its own replica's parameters with the same options. A step then
  // combines the gradients so that every replica holds the combined gradient (one all-reduce over a flat buffer when the
  // replicas sit on distinct CUDA devices, else over the peer link), and every replica applies its optimizer on its own
  // device. No parameters travel between devices after the update, which is most of the traffic of the other form.
  // The replicas must start with equal values (the constructor copies the primary's into the others) and the optimizers
  // must start in the same state, as a new optimizer does.
  DataParallel(std::vector<Module*> replicas, std::vector<optim::Optimizer*> optimizers, DataParallelOptions options = {})
      : replicas_(std::move(replicas)), optimizer_(nullptr), optimizers_(std::move(optimizers)), options_(options) {
    PLUSS_CHECK(!replicas_.empty(), "pluss::nn::parallel::DataParallel: at least one replica is needed");
    PLUSS_CHECK(optimizers_.size() == replicas_.size(),
                "pluss::nn::parallel::DataParallel: " + std::to_string(optimizers_.size()) + " optimizers for " +
                    std::to_string(replicas_.size()) + " replicas; each replica needs its own");
    PLUSS_CHECK(options_.workers >= 0, "pluss::nn::parallel::DataParallel: workers must be 0 (all threads) or more");
    for (std::size_t i = 0; i < replicas_.size(); ++i) {
      PLUSS_CHECK(replicas_[i] != nullptr, "pluss::nn::parallel::DataParallel: replica " + std::to_string(i) + " is empty");
      PLUSS_CHECK(optimizers_[i] != nullptr, "pluss::nn::parallel::DataParallel: optimizer " + std::to_string(i) + " is empty");
    }
    check_replicas_();
    sync();
  }

  [[nodiscard]] std::int64_t size() const noexcept { return static_cast<std::int64_t>(replicas_.size()); }
  [[nodiscard]] Module& primary() noexcept { return *replicas_.front(); }

  // Copies the primary's parameters (and buffers) into every replica. step() does it after every update; call it
  // yourself after changing the primary by hand, for example after loading a checkpoint.
  void sync() {
    check_replicas_();
    const auto source = replicas_.front()->parameters();
    for (std::size_t r = 1; r < replicas_.size(); ++r) {
      const auto target = replicas_[r]->parameters();
      for (std::size_t k = 0; k < source.size(); ++k) copy_(*source[k], *target[k]);
      const auto source_buffers = replicas_.front()->buffers();
      const auto target_buffers = replicas_[r]->buffers();
      for (std::size_t k = 0; k < source_buffers.size(); ++k) copy_(*source_buffers[k], *target_buffers[k]);
    }
  }

  // One training step on `batch` (each tensor is cut along dimension 0 into one shard per replica): every replica
  // computes its loss on its shard, runs backward, the gradients are combined by shard size and applied once to the
  // primary through the optimizer, and the new values go to the replicas. Returns the loss of the whole batch.
  Series step(const std::vector<Series>& batch, const ShardLoss& loss) {
    PLUSS_CHECK(!batch.empty(), "pluss::nn::parallel::DataParallel::step: the batch holds no tensors");
    PLUSS_CHECK(static_cast<bool>(loss), "pluss::nn::parallel::DataParallel::step: the loss function is empty");
    PLUSS_CHECK(options_.reduction != LossReduction::None,
                "pluss::nn::parallel::DataParallel::step: the reduction must be Mean or Sum, not None");
    const std::int64_t replicas = size();
    const std::vector<double> shard_weights = shard_weights_();
    std::vector<std::vector<Series>> shards(static_cast<std::size_t>(replicas));
    for (std::size_t t = 0; t < batch.size(); ++t) {
      PLUSS_CHECK(batch[t].defined() && batch[t].dim() >= 1 && batch[t].sizes()[0] == batch.front().sizes()[0],
                  "pluss::nn::parallel::DataParallel::step: every tensor of the batch needs the same number of rows");
      auto cut = shard_weights.empty() ? split(batch[t], replicas) : split(batch[t], shard_weights);
      for (std::int64_t r = 0; r < replicas; ++r) shards[static_cast<std::size_t>(r)].push_back(std::move(cut[static_cast<std::size_t>(r)]));
    }
    std::vector<double> weights(static_cast<std::size_t>(replicas), 1.0);
    if (options_.reduction == LossReduction::Mean) {
      for (std::int64_t r = 0; r < replicas; ++r) weights[static_cast<std::size_t>(r)] = static_cast<double>(shards[static_cast<std::size_t>(r)].front().sizes()[0]);
    }
    if (options_.buffers == BufferPolicy::Refuse) {
      PLUSS_CHECK(replicas_.front()->buffers().empty(),
                  "pluss::nn::parallel::DataParallel::step: the model has buffers (the running statistics of a "
                  "normalization layer), which depend on how the batch is cut; set DataParallelOptions::buffers to "
                  "Primary or Average to accept that");
    }
    const bool training = replicas_.front()->is_training();
    std::vector<std::vector<Series>> grads(static_cast<std::size_t>(replicas));
    std::vector<double> losses(static_cast<std::size_t>(replicas), 0.0);
    std::vector<Series> loss_values(static_cast<std::size_t>(replicas), pluss::series::undefined());

    auto run = [&](std::int64_t r) {
      Module& model = *replicas_[static_cast<std::size_t>(r)];
      auto params = model.parameters();
      // A replica on a CUDA device computes on it, whichever thread runs it.
      const auto on_device = detail::guard_for(anchor_(model));
      auto& mine = shards[static_cast<std::size_t>(r)];
      if (anchor_(model).platform() == pluss::pCUDA) {
        for (Series& part : mine) {
          if (part.platform() != pluss::pCUDA || part.device_index() != anchor_(model).device_index()) {
            part = part.to(pluss::pCUDA, anchor_(model).device_index());
          }
        }
      }
      model.train(training);
      pluss::codem::series_tape::prepare_tracked_leaves(std::span<Series* const>(params.data(), params.size()));
      Series value = loss(r, mine);
      PLUSS_CHECK(value.defined() && value.numel() == 1,
                  "pluss::nn::parallel::DataParallel::step: the loss of replica " + std::to_string(r) + " must be one number");
      value.reverse();
      auto& pack = grads[static_cast<std::size_t>(r)];
      pack.reserve(params.size());
      for (Series* p : params) {
        pack.push_back(p->has_sensitivity() ? p->sensitivity().detach().contiguous() : pluss::series::undefined());
      }
      loss_values[static_cast<std::size_t>(r)] = value.detach();
    };
    if (replicas == 1) {
      run(0);
    } else {
      pluss::tils::ParforOptions parfor_options;
      parfor_options.workers = options_.workers;
      pluss::tils::parfor(replicas, [&](std::int64_t r) { run(r); }, parfor_options);
    }

    const bool mean = options_.reduction == LossReduction::Mean;
    if (!optimizers_.empty()) {
      std::vector<std::vector<Series>> each = reduce_each_(grads, weights, mean);
      if (options_.buffers == BufferPolicy::Average && replicas > 1) average_buffers_(weights);
      auto apply = [&](std::int64_t r) {
        const auto on_device = detail::guard_for(anchor_(*replicas_[static_cast<std::size_t>(r)]));
        optimizers_[static_cast<std::size_t>(r)]->step(each[static_cast<std::size_t>(r)]);
      };
      if (replicas == 1) {
        apply(0);
      } else {
        pluss::tils::ParforOptions parfor_options;
        parfor_options.workers = options_.workers;
        pluss::tils::parfor(replicas, apply, parfor_options);
      }
      sync_buffers_();
    } else {
      const std::vector<Series> combined = reduce_(grads, weights, mean);
      if (options_.buffers == BufferPolicy::Average && replicas > 1) average_buffers_(weights);
      {
        const auto on_primary = detail::guard_for(anchor_(*replicas_.front()));
        optimizer_->step(combined);
      }

      sync();
    }

    double weight_sum = 0.0;
    for (const double w : weights) weight_sum += w;
    Series whole = pluss::series::undefined();
    const auto on_home = detail::guard_for(anchor_(*replicas_.front()));
    for (std::int64_t r = 0; r < replicas; ++r) {
      const Series v = detail::place_like(loss_values[static_cast<std::size_t>(r)], anchor_(*replicas_.front()));
      const double w = mean ? weights[static_cast<std::size_t>(r)] / weight_sum : 1.0;
      const Series part = v.mul(detail::scalar_like(w, v));
      whole = whole.defined() ? whole.add(part) : part;
    }
    return whole;
  }

  Series step(const Series& inputs, const Series& targets, const ShardLoss& loss) {
    return step(std::vector<Series>{inputs, targets}, loss);
  }

 private:
  // One parameter of the model, which says where the model lives; undefined when it has none.
  static Series anchor_(Module& model) {
    const auto params = model.parameters();
    return params.empty() ? pluss::series::undefined() : *params.front();
  }

  // True when the replicas sit on distinct CUDA devices, which is what an all-reduce needs.
  // The weights that cut a batch, or none for equal shards.
  std::vector<double> shard_weights_() {
    if (options_.shards == Shards::Equal) return {};
    const std::size_t replicas = replicas_.size();
    if (options_.shards == Shards::Given) {
      PLUSS_CHECK(options_.weights.size() == replicas,
                  "pluss::nn::parallel::DataParallel: " + std::to_string(options_.weights.size()) + " weights for " +
                      std::to_string(replicas) + " replicas; Shards::Given needs one per replica");
      return options_.weights;
    }
    if (speeds_.empty()) {
      for (Module* model : replicas_) {
        const Series& on = anchor_(*model);
        PLUSS_CHECK(on.platform() == pluss::pCUDA,
                    "pluss::nn::parallel::DataParallel: Shards::Speed measures CUDA devices, and a replica is on the CPU; "
                    "use Shards::Given to weigh it");
        const std::int32_t d = on.device_index();
        const double total = static_cast<double>(pluss::cuda::total_memory(d));
        speeds_.push_back(pluss::cuda::speed(d) * (total > 0.0 ? static_cast<double>(pluss::cuda::free_memory(d)) / total : 0.0));
      }
    }
    return speeds_;
  }

  bool distinct_devices_() const {
    std::vector<std::int32_t> seen;
    for (Module* replica : replicas_) {
      const Series a = anchor_(*replica);
      if (!a.defined() || a.platform() != pluss::pCUDA) return false;
      if (std::find(seen.begin(), seen.end(), a.device_index()) != seen.end()) return false;
      seen.push_back(a.device_index());
    }
    return replicas_.size() > 1;
  }

  // The buffers of the primary (running statistics of a normalization layer) go to the other replicas.
  void sync_buffers_() {
    const auto source = replicas_.front()->buffers();
    if (source.empty()) return;
    for (std::size_t r = 1; r < replicas_.size(); ++r) {
      const auto target = replicas_[r]->buffers();
      for (std::size_t k = 0; k < source.size(); ++k) copy_(*source[k], *target[k]);
    }
  }

  // The combined gradient of every replica, each on its own replica's device. Replicas on distinct CUDA devices combine
  // by one all-reduce over a flat buffer of all their gradients, as an all-reduce of a few large blocks is what a
  // device link does well; otherwise the sum is made on the primary and sent to the others.
  std::vector<std::vector<Series>> reduce_each_(std::vector<std::vector<Series>>& grads, const std::vector<double>& weights,
                                                bool mean) {
    const std::size_t replicas = grads.size();
    const std::size_t count = grads.front().size();
    double weight_sum = 0.0;
    for (const double w : weights) weight_sum += w;
    bool flat_ok = replicas > 1 && count > 0 && distinct_devices_() && pluss::cuda::collective_available() &&
                   options_.reduce != Reduce::Peer;
    if (options_.reduce == Reduce::Peer && replicas > 1 && distinct_devices_() && pluss::cuda::collective_available()) {
      flat_ok = true;  // with an optimizer for each replica the all-reduce is the better way, whatever the default says
    }
    if (flat_ok) {
      for (const auto& pack : grads) {
        for (std::size_t k = 0; k < count; ++k) {
          if (!pack[k].defined() || pack[k].scalar_type() != grads.front()[0].scalar_type() ||
              pack[k].sizes() != grads.front()[k].sizes()) {
            flat_ok = false;
          }
        }
      }
    }
    if (flat_ok) {
      std::vector<Series> flats(replicas, pluss::series::undefined());
      for (std::size_t r = 0; r < replicas; ++r) {
        const auto on_device = detail::guard_for(grads[r][0]);
        std::vector<Series> rest;
        rest.reserve(count - 1);
        for (std::size_t k = 1; k < count; ++k) rest.push_back(grads[r][k].detach().contiguous().reshape({-1}));
        const Series flat = grads[r][0].detach().contiguous().reshape({-1}).unite(rest, 0, true);
        const double w = mean ? weights[r] / weight_sum : 1.0;
        flats[r] = flat.mul(detail::scalar_like(w, flat));
      }
      pluss::cuda::all_reduce(flats);
      std::vector<std::vector<Series>> out(replicas);
      for (std::size_t r = 0; r < replicas; ++r) {
        const auto on_device = detail::guard_for(flats[r]);
        std::int64_t at = 0;
        out[r].reserve(count);
        for (std::size_t k = 0; k < count; ++k) {
          const std::int64_t n = grads[r][k].numel();
          out[r].push_back(flats[r].slice(0, at, at + n).contiguous().reshape(grads[r][k].sizes()));
          at += n;
        }
      }
      return out;
    }
    const std::vector<Series> sum = mean ? average(grads, weights) : total(grads);
    std::vector<std::vector<Series>> out(replicas);
    for (std::size_t r = 0; r < replicas; ++r) {
      const Series like = anchor_(*replicas_[r]);
      for (std::size_t k = 0; k < sum.size(); ++k) out[r].push_back(sum[k].defined() ? detail::place_like(sum[k], like) : sum[k]);
    }
    return out;
  }

  // The combined gradients, on the primary's device.
  std::vector<Series> reduce_(std::vector<std::vector<Series>>& grads, const std::vector<double>& weights, bool mean) {
    bool collective = options_.reduce == Reduce::Collective;
    if (options_.reduce == Reduce::Auto) collective = distinct_devices_() && pluss::cuda::collective_available();
    if (!collective) return mean ? average(grads, weights) : total(grads);
    PLUSS_CHECK(distinct_devices_(),
                "pluss::nn::parallel::DataParallel::step: Reduce::Collective needs every replica on a CUDA device of its own");
    PLUSS_CHECK(pluss::cuda::collective_available(),
                std::string("pluss::nn::parallel::DataParallel::step: Reduce::Collective was asked for but ") + pluss::cuda::collective_error());
    double weight_sum = 0.0;
    for (const double w : weights) weight_sum += w;
    const std::size_t count = grads.front().size();
    std::vector<Series> out;
    out.reserve(count);
    for (std::size_t k = 0; k < count; ++k) {
      bool all_defined = true;
      for (const auto& pack : grads) all_defined = all_defined && pack[k].defined();
      if (!all_defined) {  // a gradient some replica never made: the peer path treats it as zero
        std::vector<std::vector<Series>> one;
        for (const auto& pack : grads) one.push_back({pack[k]});
        out.push_back((mean ? average(one, weights) : total(one)).front());
        continue;
      }
      // Each replica weighs its own gradient, then the sum over the devices is the weighted mean.
      std::vector<Series> parts;
      for (std::size_t r = 0; r < grads.size(); ++r) {
        const auto on_device = detail::guard_for(grads[r][k]);
        const double w = mean ? weights[r] / weight_sum : 1.0;
        parts.push_back(grads[r][k].detach().mul(detail::scalar_like(w, grads[r][k])).contiguous());
      }
      pluss::cuda::all_reduce(parts);
      out.push_back(parts.front());
    }
    return out;
  }

  static void copy_(const Series& from, Series& to) {
    if (!from.defined()) {
      to = pluss::series::undefined();
      return;
    }
    const bool tracks = to.defined() ? to.tracks_slope() : from.tracks_slope();
    // A replica on another CUDA device gets the values over the peer link; on the same device it gets a copy.
    Series fresh = to.defined() && to.platform() == pluss::pCUDA && from.platform() == pluss::pCUDA &&
                           to.device_index() != from.device_index()
                       ? from.detach().to(pluss::pCUDA, to.device_index())
                       : [&] {
                           const auto here = detail::guard_for(from);
                           return from.detach().clone();
                         }();
    fresh.tracks_slope_(tracks);
    to = std::move(fresh);
  }

  void average_buffers_(const std::vector<double>& weights) {
    std::vector<std::vector<Series>> packs;
    for (Module* replica : replicas_) {
      std::vector<Series> pack;
      for (Series* b : replica->buffers()) pack.push_back(*b);
      packs.push_back(std::move(pack));
    }
    const auto mean = average(packs, weights);
    const auto target = replicas_.front()->buffers();
    for (std::size_t k = 0; k < target.size(); ++k) {
      if (mean[k].defined()) copy_(mean[k], *target[k]);
    }
  }

  void check_replicas_() {
    const auto reference = replicas_.front()->named_parameters();
    const auto reference_buffers = replicas_.front()->named_buffers();
    for (std::size_t r = 0; r < replicas_.size(); ++r) {
      const std::string who = "pluss::nn::parallel::DataParallel: replica " + std::to_string(r);
      const auto params = replicas_[r]->named_parameters();
      PLUSS_CHECK(params.size() == reference.size(),
                  who + " has " + std::to_string(params.size()) + " parameters but the primary has " +
                      std::to_string(reference.size()));
      for (std::size_t k = 0; k < params.size(); ++k) {
        const Series& a = *reference[k].series;
        const Series& b = *params[k].series;
        PLUSS_CHECK(params[k].name == reference[k].name,
                    who + " has a parameter named " + params[k].name + " where the primary has " + reference[k].name);
        PLUSS_CHECK(a.defined() && b.defined() && a.sizes() == b.sizes(),
                    who + ": parameter " + params[k].name + " has a different shape from the primary's");
        PLUSS_CHECK(a.platform() == b.platform(),
                    who + ": parameter " + params[k].name + " lives on a different platform from the primary's; all "
                          "replicas must share one platform, and nothing is copied through the host");
        PLUSS_CHECK(a.scalar_type() == b.scalar_type(),
                    who + ": parameter " + params[k].name + " has a different type from the primary's");
        PLUSS_CHECK(b.device_index() == params[0].series->device_index(),
                    who + ": its parameters are spread over more than one CUDA device; one replica lives on one device");
      }
      const auto buffers = replicas_[r]->named_buffers();
      PLUSS_CHECK(buffers.size() == reference_buffers.size(),
                  who + " has " + std::to_string(buffers.size()) + " buffers but the primary has " +
                      std::to_string(reference_buffers.size()));
      for (std::size_t k = 0; k < buffers.size(); ++k) {
        const Series& a = *reference_buffers[k].series;
        const Series& b = *buffers[k].series;
        PLUSS_CHECK(a.defined() == b.defined() && (!a.defined() || (a.sizes() == b.sizes() && a.platform() == b.platform())),
                    who + ": buffer " + buffers[k].name + " differs in shape or platform from the primary's");
      }
    }
  }

  std::vector<Module*> replicas_;
  std::vector<double> speeds_;
  optim::Optimizer* optimizer_;
  std::vector<optim::Optimizer*> optimizers_;
  DataParallelOptions options_;
};

}  // namespace pluss::ai::nn::parallel

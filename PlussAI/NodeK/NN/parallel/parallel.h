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
// be combined.

#include "NodeK/NN/modules/Module.h"
#include "NodeK/NN/modules/loss/Loss.h"
#include "NodeK/NN/optim/optim_base.h"
#include "pluss/tils/kit/parallel.h"

#include <cstdint>
#include <functional>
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

struct DataParallelOptions {
  BufferPolicy buffers = BufferPolicy::Refuse;
  // How a shard's loss was reduced over its rows, which fixes the weight of a shard in the combined gradient: Mean
  // weighs a shard by its share of the rows, Sum counts every shard once. None is refused.
  LossReduction reduction = LossReduction::Mean;
  std::int64_t workers = 0;  // at most this many replicas at once; 0: all of threads()
};

// One replica's loss on its shard: `replica` counts from 0 (0 is the primary), `shard` holds the tensors of the batch
// cut for that replica, in the order they were given to step().
using ShardLoss = std::function<Series(std::int64_t replica, const std::vector<Series>& shard)>;

namespace detail {

inline Series scalar_like(double value, const Series& like) {
  return pluss::make_series(value, Config{}.with_dtype(like.scalar_type()).with_platform(like.platform()));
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

// sum_i weights[i] * packs[i][k], for every k, adding in replica order so the result does not depend on how many
// threads produced the packs. A gradient that is undefined in a pack counts as zero there.
inline std::vector<Series> combine(const std::vector<std::vector<Series>>& packs, const std::vector<double>& weights,
                                   const char* who) {
  const std::string name = std::string("pluss::nn::parallel::") + who;
  PLUSS_CHECK(!packs.empty(), name + ": there are no gradient packs to combine");
  PLUSS_CHECK(weights.size() == packs.size(),
              name + ": " + std::to_string(weights.size()) + " weights for " + std::to_string(packs.size()) + " packs");
  const std::size_t count = packs.front().size();
  for (std::size_t i = 0; i < packs.size(); ++i) {
    PLUSS_CHECK(packs[i].size() == count, name + ": pack " + std::to_string(i) + " holds " + std::to_string(packs[i].size()) +
                                              " gradients but pack 0 holds " + std::to_string(count));
  }
  std::vector<Series> out;
  out.reserve(count);
  for (std::size_t k = 0; k < count; ++k) {
    Series sum = pluss::series::undefined();
    for (std::size_t i = 0; i < packs.size(); ++i) {
      const Series& g = packs[i][k];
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
    std::vector<std::vector<Series>> shards(static_cast<std::size_t>(replicas));
    for (std::size_t t = 0; t < batch.size(); ++t) {
      PLUSS_CHECK(batch[t].defined() && batch[t].dim() >= 1 && batch[t].sizes()[0] == batch.front().sizes()[0],
                  "pluss::nn::parallel::DataParallel::step: every tensor of the batch needs the same number of rows");
      auto cut = split(batch[t], replicas);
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
      model.train(training);
      auto params = model.parameters();
      pluss::codem::series_tape::prepare_tracked_leaves(std::span<Series* const>(params.data(), params.size()));
      Series value = loss(r, shards[static_cast<std::size_t>(r)]);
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
    const std::vector<Series> combined = mean ? average(grads, weights) : total(grads);
    if (options_.buffers == BufferPolicy::Average && replicas > 1) average_buffers_(weights);
    optimizer_->step(combined);

    sync();

    double weight_sum = 0.0;
    for (const double w : weights) weight_sum += w;
    Series whole = pluss::series::undefined();
    for (std::int64_t r = 0; r < replicas; ++r) {
      const Series& v = loss_values[static_cast<std::size_t>(r)];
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
  static void copy_(const Series& from, Series& to) {
    if (!from.defined()) {
      to = pluss::series::undefined();
      return;
    }
    const bool tracks = to.defined() ? to.tracks_slope() : from.tracks_slope();
    Series fresh = from.detach().clone();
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
  optim::Optimizer* optimizer_;
  DataParallelOptions options_;
};

}  // namespace pluss::ai::nn::parallel

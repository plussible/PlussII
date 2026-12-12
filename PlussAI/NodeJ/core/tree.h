// What the tree and ensemble models share: a node, the walk that finds the leaf each row ends in, and the split search
// for data on a GPU. The CPU grows trees with plain loops (family_*.cpp); on a GPU every split position of every
// candidate feature is scored at once with Series operations, and only the chosen split is read back.
#pragma once

#include "pluss/detail/portable_random.h"
#include "dtype.h"
#include "pluss/ai/nodej/builders.h"
#include "pluss/codem/series_factory.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace pluss::ai::nodej::trees {

struct Node {
  bool is_leaf = true;
  std::int64_t feature = -1;
  double threshold = 0.0;
  std::int64_t left = -1;
  std::int64_t right = -1;
  double value = 0.0;  // what a row ending here predicts
};

struct Split {
  bool valid = false;
  std::int64_t feature = -1;
  double threshold = 0.0;
  double gain = 0.0;
};

constexpr double kGainTie = 1e-15;  // gains this close are one: the lower feature, then the lower threshold, wins

// Gains within this of each other are one. A gain comes from running sums, and a sum of n numbers carries rounding of
// about n times what the type can resolve (a parallel scan on a GPU rounds differently from the host's one-by-one sum),
// so splits that are equal in exact arithmetic, such as those from duplicated rows, must still count as tied.
inline double gain_tie(ScalarType type, double top, std::int64_t rows) {
  return std::max(kGainTie, 4.0 * static_cast<double>(rows) * ::pluss::ai::epsilon_of(type) * std::abs(top));
}

// An impurity or gain this small is rounding, not information: fixed in 64-bit, and in a shorter type the square of what
// the type can resolve of the largest label (a mean of equal labels is only that close to them).
inline double impurity_floor(const Series& labels) {
  if (labels.scalar_type() == ScalarType::Float64) return 1e-14;
  const double reach = 4.0 * ::pluss::ai::epsilon_of(labels.scalar_type()) * std::max(1.0, labels.abs().max().item<double>());
  return std::max(1e-14, reach * reach);
}

inline bool better(const Split& candidate, const Split& incumbent) {
  if (!candidate.valid) return false;
  if (!incumbent.valid) return true;
  if (candidate.gain > incumbent.gain + kGainTie) return true;
  return std::abs(candidate.gain - incumbent.gain) <= kGainTie &&
         (candidate.feature < incumbent.feature ||
          (candidate.feature == incumbent.feature && candidate.threshold < incumbent.threshold));
}

// The floating type trees compute in: Metal has no 64-bit floats.
inline ScalarType real_of(pluss::Platform platform) {
  return platform == pluss::pMPS ? ScalarType::Float32 : ScalarType::Float64;
}

inline Series indices_on(const std::vector<std::int64_t>& values, pluss::Platform platform) {
  const Series on_host = pluss::make_series(values, {static_cast<std::int64_t>(values.size())},
                                            Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU));
  return platform == pluss::pCPU ? on_host : on_host.to(platform);
}

inline Series reals_on(const std::vector<double>& values, pluss::Platform platform) {
  const Series on_host = pluss::make_series(values, {static_cast<std::int64_t>(values.size())},
                                            Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU));
  return platform == pluss::pCPU ? on_host : on_host.to(real_of(platform)).to(platform);
}

inline std::vector<double> host_reals(const Series& values) {
  return values.to(pluss::pCPU).to(ScalarType::Float64).contiguous().host<double>().array().data;
}

inline std::vector<std::int64_t> host_indices(const Series& values) {
  return values.to(pluss::pCPU).to(ScalarType::Int64).contiguous().host<std::int64_t>().array().data;
}

// `count` rows drawn with the chance each weight gives, where the weights are: the draw of a discrete distribution
// (one uniform number per row from `rng`, placed among the running totals), so the numbers come from the host stream and
// the placing is done where the weights are.
inline Series weighted_draw(std::mt19937_64& rng, const Series& weights, std::int64_t count) {
  const std::int64_t n = weights.numel();
  const Series running = weights.cumsum(0);
  const Series totals = running.div(running.select(0, n - 1));
  std::vector<double> u(static_cast<std::size_t>(count));
  for (double& v : u) v = ::pluss::detail::portable_unit(rng);
  return ranked_among(totals, reals_on(u, weights.platform()).to(totals.scalar_type()), true).clamp(0, n - 1);
}

// The node each row of `x` [rows, features] ends in, as an index Series where `x` is.
inline Series leaves(const Series& x, const std::vector<Node>& nodes) {
  const std::int64_t rows = x.sizes()[0];
  const std::int64_t features = x.sizes()[1];
  const pluss::Platform platform = x.platform();
  if (platform == pluss::pCPU) {
    const std::vector<double> values = host_reals(x);
    std::vector<std::int64_t> out(static_cast<std::size_t>(rows), 0);
    for (std::int64_t i = 0; i < rows; ++i) {
      std::int64_t at = 0;
      while (!nodes[static_cast<std::size_t>(at)].is_leaf) {
        const Node& node = nodes[static_cast<std::size_t>(at)];
        at = values[static_cast<std::size_t>(i * features + node.feature)] < node.threshold ? node.left : node.right;
      }
      out[static_cast<std::size_t>(i)] = at;
    }
    return indices_on(out, platform);
  }

  // On a GPU all rows step down together. A leaf points at itself, so rows that arrive early stay put.
  std::vector<std::int64_t> feature, left, right, depth(nodes.size(), 0);
  std::vector<double> threshold;
  std::int64_t deepest = 0;
  for (std::size_t i = 0; i < nodes.size(); ++i) {
    const Node& node = nodes[i];
    const std::int64_t self = static_cast<std::int64_t>(i);
    feature.push_back(node.is_leaf ? 0 : node.feature);
    threshold.push_back(node.is_leaf ? 0.0 : node.threshold);
    left.push_back(node.is_leaf ? self : node.left);
    right.push_back(node.is_leaf ? self : node.right);
    if (node.is_leaf) continue;
    depth[static_cast<std::size_t>(node.left)] = depth[static_cast<std::size_t>(node.right)] = depth[i] + 1;  // children follow parents
    deepest = std::max(deepest, depth[i] + 1);
  }
  const Series features_at = indices_on(feature, platform), thresholds_at = reals_on(threshold, platform);
  const Series lefts = indices_on(left, platform), rights = indices_on(right, platform);
  Series at = indices_on(std::vector<std::int64_t>(static_cast<std::size_t>(rows), 0), platform);
  for (std::int64_t level = 0; level < deepest; ++level) {
    const Series column = features_at.index_select(0, at).reshape({rows, 1});
    const Series value = x.gather(1, column).reshape({rows});
    const Series goes_left = value.lt(thresholds_at.index_select(0, at));
    at = lefts.index_select(0, at).where(goes_left, rights.index_select(0, at));
  }
  return at;
}

// The prediction for each row of `x`, in the type trees compute in, where `x` is.
inline Series predict(const Series& x, const std::vector<Node>& nodes) {
  std::vector<double> value;
  value.reserve(nodes.size());
  for (const Node& node : nodes) value.push_back(node.value);
  return reals_on(value, x.platform()).index_select(0, leaves(x, nodes));
}

// The training rows that reached one node: a list on the CPU, an index Series on a GPU.
struct Rows {
  std::vector<std::int64_t> host{};
  Series device = pluss::series::undefined();
  std::int64_t count = 0;
};

inline Rows all_rows(std::int64_t count, pluss::Platform platform) {
  Rows rows;
  rows.count = count;
  rows.host.resize(static_cast<std::size_t>(count));
  for (std::int64_t i = 0; i < count; ++i) rows.host[static_cast<std::size_t>(i)] = i;
  if (platform != pluss::pCPU) {
    rows.device = indices_on(rows.host, platform);
    rows.host.clear();
  }
  return rows;
}

// The rows left and right of a split, on a GPU.
inline std::pair<Rows, Rows> split_rows(const Series& x, const Rows& rows, const Split& split) {
  const Series values = x.select(1, split.feature).index_select(0, rows.device);
  const Series goes_left = values.lt(split.threshold);
  const auto side = [&](const Series& keep) {
    Rows out;
    const Series positions = keep.nonzero().reshape({-1});
    out.count = positions.numel();
    if (out.count > 0) out.device = rows.device.index_select(0, positions);
    return out;
  };
  return {side(goes_left), side(goes_left.logical_not())};
}

// A node's candidate features, each column sorted: values [n, k] and the order that sorts each of them.
struct Sorted {
  Series values;
  Series order;
};

inline Sorted sort_columns(const Series& x, const Rows& rows, const std::vector<std::int64_t>& features) {
  const Series block = x.index_select(0, rows.device).index_select(1, indices_on(features, x.platform()));
  const Series order = block.argsort(0, false, true).contiguous();
  return {block.gather(0, order).contiguous(), order};
}

// `stat` [n] arranged as each column of `sorted` is, then summed down it: what a split after row i puts on the left.
inline Series left_sums(const Series& stat, const Sorted& sorted) {
  const std::int64_t n = sorted.order.sizes()[0];
  const std::int64_t k = sorted.order.sizes()[1];
  const Series arranged = stat.index_select(0, sorted.order.reshape({n * k})).reshape({n, k});
  return arranged.cumsum(0).slice(0, 0, n - 1);
}

// The best of the gains [n - 1, k], where row i splits between sorted rows i and i + 1. A split is allowed where the two
// values differ and both sides keep `min_leaf` rows; `usable` rules out more.
inline Split best_split(const Series& gains, const Sorted& sorted, const std::vector<std::int64_t>& features,
                        std::int64_t min_leaf, const Series& usable = pluss::series::undefined()) {
  const std::int64_t n = sorted.values.sizes()[0];
  const std::int64_t k = sorted.values.sizes()[1];
  const pluss::Platform platform = sorted.values.platform();
  std::vector<std::int64_t> position(static_cast<std::size_t>(n - 1));
  for (std::int64_t i = 0; i < n - 1; ++i) position[static_cast<std::size_t>(i)] = i + 1;  // rows on the left
  const Series left_count = indices_on(position, platform);
  const Series big_enough = left_count.ge(min_leaf).logical_and(left_count.le(n - min_leaf)).reshape({n - 1, 1});
  Series allowed = sorted.values.slice(0, 0, n - 1).ne(sorted.values.slice(0, 1, n)).logical_and(big_enough);
  if (usable.defined()) allowed = allowed.logical_and(usable);

  const double none = -std::numeric_limits<double>::infinity();
  const Series scored = gains.masked_fill(allowed.logical_not(), none);
  Split best;
  const double top = scored.amax().item<double>();
  if (!(top > none)) return best;

  // Feature by feature, thresholds rising: the first position within a tie of the top is the one to take.
  const Series near_top = scored.transpose(0, 1).contiguous().reshape({k * (n - 1)}).ge(top - gain_tie(gains.scalar_type(), top, n));
  const std::int64_t at = near_top.to(ScalarType::Int64).argmax().item<std::int64_t>();
  const std::int64_t column = at / (n - 1);
  const std::int64_t row = at % (n - 1);
  const double low = sorted.values.select(1, column).select(0, row).item<double>();
  const double high = sorted.values.select(1, column).select(0, row + 1).item<double>();
  best.valid = true;
  best.feature = features[static_cast<std::size_t>(column)];
  best.threshold = low + (high - low) * 0.5;
  best.gain = scored.select(1, column).select(0, row).item<double>();
  return best;
}

}  // namespace pluss::ai::nodej::trees

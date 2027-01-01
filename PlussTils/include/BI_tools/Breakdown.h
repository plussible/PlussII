#pragma once

// Breakdowns of one number by the values of text columns, as plain values with no drawing: a tree that opens a number into its
// parts level by level, and a ranking of the column values that move a number most. The editor draws them as visuals;
// a program can call them on any table.

#include <BI_tools/EditorOperations.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace pluss::bi::editor::breakdown {

using operations::Frame;

struct Node {
  std::string label;
  double value = 0.0;
  std::size_t hidden = 0;   // branches under this node that were left out because only the largest are kept
  std::vector<Node> children;
};

namespace detail {
inline std::vector<std::string> text_of(const Frame& frame, const std::string& column) {
  const auto values = frame.features(column).as_note().vector();
  return {values.begin(), values.end()};
}
}  // namespace detail

// Opens `total` (the statistic of the whole column) into its parts by the first level, each part into its parts by the next level,
// and so on to `depth` levels. Each node keeps its `branches` largest children. One pass over the rows for each level.
inline Node tree(const Frame& frame, const std::vector<std::string>& levels, const std::string& measure,
                 std::string_view statistic, double total, std::string root_label,
                 std::size_t branches, std::size_t depth) {
  if (levels.empty()) throw pluss::Error("Choose at least one column to break the number down by");
  using Path = std::vector<std::string>;
  std::map<Path, std::vector<std::pair<std::string, double>>> parts;   // a parent's path -> its children
  const auto reach = std::min(levels.size(), depth);
  for (std::size_t d = 1; d <= reach; ++d) {
    const std::vector<std::string> keys(levels.begin(), levels.begin() + static_cast<std::ptrdiff_t>(d));
    const auto sums = operations::summarize_by(frame, keys, measure, statistic);
    std::vector<std::vector<std::string>> labels;
    for (const auto& key : keys) labels.push_back(detail::text_of(sums, key));
    const auto values = sums.features(sums.features().back()).as_series().items<double>();
    for (std::size_t row = 0; row < values.size(); ++row) {
      Path parent;
      for (std::size_t i = 0; i + 1 < d; ++i) parent.push_back(labels[i][row]);
      parts[parent].emplace_back(labels[d - 1][row], values[row]);
    }
  }
  const auto fill = [&](auto&& self, Node& node, Path& path) -> void {
    const auto found = parts.find(path);
    if (found == parts.end()) return;
    auto children = found->second;
    std::stable_sort(children.begin(), children.end(), [](const auto& a, const auto& b) {
      if (std::isnan(a.second) != std::isnan(b.second)) return !std::isnan(a.second);
      return a.second > b.second;
    });
    if (children.size() > branches) { node.hidden = children.size() - branches; children.resize(branches); }
    for (const auto& [label, value] : children) {
      Node child{label, value, 0, {}};
      path.push_back(label);
      self(self, child, path);
      path.pop_back();
      node.children.push_back(std::move(child));
    }
  };
  Node root{std::move(root_label), total, 0, {}};
  Path path;
  fill(fill, root, path);
  return root;
}

// One column value and how the number behaves when the column has it.
struct Influencer {
  std::string column, value;
  std::size_t rows = 0;     // rows that have this value (and a number)
  double average = 0.0;     // the mean of the number over those rows
  double others = 0.0;      // the mean over every other row
  double strength = 0.0;    // |average - others| in units of the standard error of that difference; larger means a firmer influence
};

// Ranks the values of the text columns by how far the mean of `target` moves when a row has that value, compared with every
// other row. A value needs `min_rows` rows, and a column with more than `max_values` distinct values is a label, not a category.
inline std::vector<Influencer> influencers(const Frame& frame, const std::vector<std::string>& columns, const std::string& target,
                                           std::size_t min_rows, std::size_t max_values, std::size_t listed) {
  const auto series = frame.features(target).as_series().to(pluss::ScalarType::Float64);
  const double all_sum = series.sum().item<double>();
  const double all_count = static_cast<double>(series.numel() - frame.features(target).nnull());
  const double spread = series.std().item<double>();
  if (all_count < 2.0 || !(spread > 0.0)) throw pluss::Error("The number does not vary, so nothing influences it");
  std::vector<Influencer> found;
  for (const auto& column : columns) {
    if (column == target) continue;
    const auto sums = operations::summarize_by(frame, {column}, target, "sum");
    const auto counts = operations::summarize_by(frame, {column}, target, "count");
    const auto names = detail::text_of(sums, column);
    if (names.size() > max_values) continue;
    const auto totals = sums.features(sums.features().back()).as_series().items<double>();
    const auto sizes = counts.features(counts.features().back()).as_series().items<double>();
    for (std::size_t i = 0; i < names.size(); ++i) {
      const double n = sizes[i], rest = all_count - n;
      if (n < static_cast<double>(min_rows) || rest < static_cast<double>(min_rows)) continue;
      Influencer item;
      item.column = column;
      item.value = names[i];
      item.rows = static_cast<std::size_t>(n);
      item.average = totals[i] / n;
      item.others = (all_sum - totals[i]) / rest;
      item.strength = std::abs(item.average - item.others) / (spread * std::sqrt(1.0 / n + 1.0 / rest));
      found.push_back(std::move(item));
    }
  }
  std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.strength > b.strength; });
  if (found.size() > listed) found.resize(listed);
  return found;
}

}  // namespace pluss::bi::editor::breakdown

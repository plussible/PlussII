#pragma once

// Order statistics of a run of numbers found by selection instead of by sorting the whole run: the values at the positions a set of
// percentile points needs are put in place one after another, each selection working on what is left of the run.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace pluss::table::detail {

// More needed positions than this and a full sort costs less than that many selections.
inline constexpr std::size_t kSelectionsBeforeSort = 12;

// The value at each point of `points` (each in [0, 1]) by linear interpolation between the two neighbouring order statistics, the
// position of a point being point * (n - 1). `values` is reordered. It must hold at least one number and no NaN.
inline std::vector<double> order_statistics(std::vector<double>& values, std::span<const double> points) {
  const auto n = values.size();
  std::vector<std::size_t> needed;
  needed.reserve(points.size() * 2);
  for (const double point : points) {
    const double position = point * static_cast<double>(n - 1);
    needed.push_back(static_cast<std::size_t>(std::floor(position)));
    needed.push_back(static_cast<std::size_t>(std::ceil(position)));
  }
  std::sort(needed.begin(), needed.end());
  needed.erase(std::unique(needed.begin(), needed.end()), needed.end());
  if (needed.size() > kSelectionsBeforeSort) {
    std::sort(values.begin(), values.end());
  } else {
    std::size_t from = 0;
    for (const auto at : needed) {
      std::nth_element(values.begin() + static_cast<std::ptrdiff_t>(from), values.begin() + static_cast<std::ptrdiff_t>(at), values.end());
      from = at + 1;
    }
  }
  std::vector<double> out;
  out.reserve(points.size());
  for (const double point : points) {
    const double position = point * static_cast<double>(n - 1);
    const double below = std::floor(position);
    const double weight = position - below;
    out.push_back(values[static_cast<std::size_t>(below)] * (1.0 - weight) + values[static_cast<std::size_t>(std::ceil(position))] * weight);
  }
  return out;
}

}  // namespace pluss::table::detail

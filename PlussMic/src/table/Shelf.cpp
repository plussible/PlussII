#include "common/FanOut.h"
#include "table/KeyTable.h"
#include "table/OrderStats.h"
#include "table/Shelf.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cctype>
#include <cmath>
#include <concepts>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <regex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>


#include "CodeM/core/Errors.h"
#include "CodeM/core/ScalarType.h"
#include "CodeN/core/OpsInternal.h"
#include "table/NonFinite.h"
#include "table/Spread.h"
#include "pluss/codeh/timeline_factory.h"
#include "scribble/Slot.h"
#include "kindle/Stream.h"
#include "table/DataFrame.h"
#include "table/display/Display.h"
#include <pluss/tils/kit/output.h>

namespace pluss::table {

#include "table/ops/shelf/ShelfInternals.inc"
#include "table/ops/shared/GroupInternals.inc"
#include "table/ops/shared/TimeAxis.inc"
#include "table/ops/shelf/ShelfAlignment.inc"
#include "table/ops/shelf/ShelfCoreOps.inc"
#include "table/ops/shelf/ShelfGroup.inc"
#include "table/ops/shelf/ShelfAdvancedOps.inc"
#include "table/ops/shelf/ShelfOperatorsAndValue.inc"

std::optional<detail::CellGroups> detail::cell_groups_of(const Shelf& column) { return cell_groups(column); }

std::optional<std::vector<std::int64_t>> detail::top_rows_of(const Shelf& column, std::int64_t n, bool largest) {
  return top_rows_in_place(column, n, largest);
}

std::optional<detail::ArgExtreme> detail::arg_extreme_of(const Shelf& shelf, bool want_min) {
  if (shelf.kind() != ShelfKind::Series) return std::nullopt;
  const auto series = shelf.as_series();
  if (!series.is_cpu() || !series.is_contiguous() || series.dim() != 1) return std::nullopt;
  pluss::Series valid = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(shelf)) {
    valid = detail::validity_mask(shelf)->contiguous();
    if (!valid.is_cpu()) return std::nullopt;
    ok = reinterpret_cast<const bool*>(valid.raw_data());
  }
  const auto n = series.numel();
  const auto scan = [&](auto sample) -> std::optional<ArgExtreme> {
    using T = decltype(sample);
    const auto* v = reinterpret_cast<const T*>(series.raw_data());
    std::int64_t best = -1, seen = 0;
    for (std::int64_t i = 0; i < n; ++i) {
      if (ok != nullptr && !ok[i]) continue;
      const T x = v[i];
      if constexpr (std::is_floating_point_v<T>) {
        if (x != x) return std::nullopt;
      }
      ++seen;
      if (best < 0 || (want_min ? x < v[best] : x > v[best])) best = i;
    }
    return ArgExtreme{best < 0 ? 0 : best, seen};
  };
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64: return scan(double{});
    case pluss::codem::ScalarType::Float32: return scan(float{});
    case pluss::codem::ScalarType::Int64: return scan(std::int64_t{});
    case pluss::codem::ScalarType::Int32: return scan(std::int32_t{});
    default: return std::nullopt;
  }
}

std::optional<detail::PairMoments> detail::pair_moments_of(const Shelf& x, const Shelf& y, bool finite_only) {
  if (x.kind() != ShelfKind::Series || y.kind() != ShelfKind::Series || x.size() != y.size()) return std::nullopt;
  auto xs = x.as_series();
  auto ys = y.as_series();
  if (!xs.is_cpu() || !ys.is_cpu() || xs.dim() != 1 || ys.dim() != 1) return std::nullopt;
  if (xs.scalar_type() != pluss::codem::ScalarType::Float64) xs = xs.to(pluss::codem::ScalarType::Float64);
  if (ys.scalar_type() != pluss::codem::ScalarType::Float64) ys = ys.to(pluss::codem::ScalarType::Float64);
  xs = xs.contiguous();
  ys = ys.contiguous();
  const auto* px = reinterpret_cast<const double*>(xs.raw_data());
  const auto* py = reinterpret_cast<const double*>(ys.raw_data());
  pluss::Series vx = pluss::series::undefined(), vy = pluss::series::undefined();
  const bool* okx = nullptr;
  const bool* oky = nullptr;
  if (detail::has_mask(x)) {
    vx = detail::validity_mask(x)->contiguous();
    if (!vx.is_cpu()) return std::nullopt;
    okx = reinterpret_cast<const bool*>(vx.raw_data());
  }
  if (detail::has_mask(y)) {
    vy = detail::validity_mask(y)->contiguous();
    if (!vy.is_cpu()) return std::nullopt;
    oky = reinterpret_cast<const bool*>(vy.raw_data());
  }
  const auto size = xs.numel();
  const auto used = [&](std::int64_t i) {
    if (okx != nullptr && !okx[i]) return false;
    if (oky != nullptr && !oky[i]) return false;
    return !finite_only || (std::isfinite(px[i]) && std::isfinite(py[i]));
  };
  // Sums are taken in blocks, each block added to the total once, so a long run does not lose its small terms.
  constexpr std::int64_t kBlock = 1024;
  PairMoments out;
  double total_x = 0.0, total_y = 0.0;
  for (std::int64_t begin = 0; begin < size; begin += kBlock) {
    const auto end = std::min(size, begin + kBlock);
    double bx = 0.0, by = 0.0;
    for (std::int64_t i = begin; i < end; ++i) {
      if (used(i)) {
        ++out.n;
        bx += px[i];
        by += py[i];
      }
    }
    total_x += bx;
    total_y += by;
  }
  if (out.n == 0) return out;
  out.mean_x = total_x / static_cast<double>(out.n);
  out.mean_y = total_y / static_cast<double>(out.n);
  double txx = 0.0, tyy = 0.0, txy = 0.0;
  for (std::int64_t begin = 0; begin < size; begin += kBlock) {
    const auto end = std::min(size, begin + kBlock);
    double bxx = 0.0, byy = 0.0, bxy = 0.0;
    for (std::int64_t i = begin; i < end; ++i) {
      if (used(i)) {
        const double dx = px[i] - out.mean_x;
        const double dy = py[i] - out.mean_y;
        bxx += dx * dx;
        byy += dy * dy;
        bxy += dx * dy;
      }
    }
    txx += bxx;
    tyy += byy;
    txy += bxy;
  }
  out.sxx = txx;
  out.syy = tyy;
  out.sxy = txy;
  return out;
}

std::optional<std::vector<double>> detail::observed_doubles_of(const Shelf& shelf, bool allow_float32) {
  if (shelf.kind() != ShelfKind::Series) return std::nullopt;
  const auto series = shelf.as_series();
  if (!series.is_cpu() || !series.is_contiguous() || series.dim() != 1) return std::nullopt;
  pluss::Series valid = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(shelf)) {
    valid = detail::validity_mask(shelf)->contiguous();
    if (!valid.is_cpu()) return std::nullopt;
    ok = reinterpret_cast<const bool*>(valid.raw_data());
  }
  const auto n = series.numel();
  const auto read = [&](auto sample) -> std::optional<std::vector<double>> {
    using T = decltype(sample);
    const auto* v = reinterpret_cast<const T*>(series.raw_data());
    std::vector<double> out;
    out.reserve(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
      if (ok != nullptr && !ok[i]) continue;
      const double x = static_cast<double>(v[i]);
      if (x != x) return std::nullopt;
      out.push_back(x);
    }
    return out;
  };
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64: return read(double{});
    case pluss::codem::ScalarType::Float32: return allow_float32 ? read(float{}) : std::nullopt;
    case pluss::codem::ScalarType::Int64: return read(std::int64_t{});
    case pluss::codem::ScalarType::Int32: return read(std::int32_t{});
    default: return std::nullopt;
  }
}

} // namespace pluss::table

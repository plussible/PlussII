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

detail::TsAlignPlan detail::ts_align_plan(const Shelf& target_axis, const Shelf& source_axis, TsAlignMode mode, std::string_view where) {
  return ts_make_align_plan_(target_axis, source_axis, mode, where);
}
Shelf detail::ts_align_apply(const detail::TsAlignPlan& plan, const Shelf& column, std::string_view where) {
  return ts_apply_align_plan_(plan, column, where);
}

Shelf detail::ts_resample_axis(const Shelf& source_axis, const pluss::Timeline::ResampleOptions& options, std::string_view where) {
  return Shelf(ts_axis_to_index_(source_axis, where).ordered().resample_bins(options).labels);
}

std::optional<detail::CellGroups> detail::row_groups_of(const std::vector<Shelf>& columns, std::int64_t rows) {
  CellGroups out;
  out.code.assign(static_cast<std::size_t>(rows), 0);
  std::int64_t groups = rows > 0 ? 1 : 0;
  for (const auto& column : columns) {
    const auto cells = cell_groups(column);
    if (!cells) return std::nullopt;
    const auto width = static_cast<std::uint64_t>(cells->first_rows.size());
    KeyTable table;
    std::int64_t next = 0;
    std::vector<std::int64_t> refined(static_cast<std::size_t>(rows));
    std::vector<std::int64_t> id_of;
    for (std::int64_t row = 0; row < rows; ++row) {
      bool added = false;
      const auto local = table.find_or_add(static_cast<std::uint64_t>(out.code[static_cast<std::size_t>(row)]) * width +
                                               static_cast<std::uint64_t>(cells->code[static_cast<std::size_t>(row)]),
                                           added);
      if (added) id_of.push_back(next++);
      refined[static_cast<std::size_t>(row)] = id_of[static_cast<std::size_t>(local)];
    }
    out.code.swap(refined);
    groups = next;
  }
  out.first_rows.assign(static_cast<std::size_t>(groups), -1);
  for (std::int64_t row = 0; row < rows; ++row) {
    auto& first = out.first_rows[static_cast<std::size_t>(out.code[static_cast<std::size_t>(row)])];
    if (first < 0) first = row;
  }
  return out;
}

std::optional<detail::CellGroups> detail::cell_groups_of(const Shelf& column) { return cell_groups(column); }

std::optional<std::vector<std::int64_t>> detail::top_rows_of(const Shelf& column, std::int64_t n, bool largest) {
  return top_rows_in_place(column, n, largest);
}

std::optional<detail::Covariance> detail::covariance_of(const Shelf& x, const Shelf& y, std::int64_t ddof, std::int64_t min_count) {
  const auto m = detail::pair_moments_of(x, y, false);
  if (!m) return std::nullopt;
  const double count = static_cast<double>(m->n);
  Covariance out;
  out.value = m->n == 0 ? std::numeric_limits<double>::quiet_NaN() : m->sxy / (count - static_cast<double>(ddof));
  if (m->n == 1) out.value = ddof > 0 ? std::numeric_limits<double>::quiet_NaN() : 0.0;
  out.known = m->n >= min_count && (m->n == 1 || count > static_cast<double>(ddof));
  return out;
}

detail::Correlation detail::pearson_from(const PairMoments& m, std::int64_t min_count) {
  Correlation out;
  out.known = m.n >= min_count && m.n > 0 && m.sxx > 0.0 && m.syy > 0.0;
  out.value = out.known ? std::clamp(m.sxy / std::sqrt(m.sxx * m.syy), -1.0, 1.0) : std::numeric_limits<double>::quiet_NaN();
  return out;
}

std::optional<std::int64_t> detail::observed_count_of(const Shelf& column) {
  if (!detail::has_mask(column)) return column.size();
  const auto flags = detail::validity_mask(column)->contiguous();
  if (!flags.is_cpu()) return std::nullopt;
  const auto* ok = reinterpret_cast<const bool*>(flags.raw_data());
  return static_cast<std::int64_t>(std::count(ok, ok + flags.numel(), true));
}

bool detail::add_observed_cases(const Shelf& column, std::int32_t* counts) {
  if (!detail::has_mask(column)) return true;  // observes every case: the caller counts those columns once, not per case
  const auto flags = detail::validity_mask(column)->contiguous();
  if (!flags.is_cpu()) return false;
  const auto* ok = reinterpret_cast<const bool*>(flags.raw_data());
  const auto rows = flags.numel();
  pluss::mic::for_row_pieces(rows, pluss::mic::row_pieces(rows, 1), [&](std::int64_t begin, std::int64_t end) {
    for (std::int64_t i = begin; i < end; ++i) counts[i] += ok[i];
  });
  return true;
}

// One whole column of each side compared in a single pass, with the type, the data pointers and the masks read once: a missing cell equals a
// missing cell and is never compared with a value, floating-point cells treat two missing numbers as equal, and text is compared by its
// characters. Returns 0 when the columns differ, 1 when they agree and -1 when the columns are of a kind or placement this pass does not read
// (the caller then compares cell by cell).
namespace {
template <class T>
int columns_equal_typed_(const Shelf& lhs, const Shelf& rhs, const bool* lm, const bool* rm) {
  const T* a = reinterpret_cast<const T*>(lhs.as_series().raw_data());
  const T* b = reinterpret_cast<const T*>(rhs.as_series().raw_data());
  const auto n = lhs.size();
  for (std::int64_t r = 0; r < n; ++r) {
    const bool lv = lm == nullptr || lm[r];
    const bool rv = rm == nullptr || rm[r];
    if (lv != rv) {
      return 0;
    }
    if (!lv) {
      continue;
    }
    if constexpr (std::is_floating_point_v<T>) {
      if (std::isnan(a[r]) || std::isnan(b[r])) {
        if (!(std::isnan(a[r]) && std::isnan(b[r]))) {
          return 0;
        }
        continue;
      }
    }
    if (a[r] != b[r]) {
      return 0;
    }
  }
  return 1;
}

bool plain_mask_(const Shelf& column, const bool*& out) {
  out = nullptr;
  if (!detail::has_mask(column)) {
    return true;
  }
  const auto& mask = *detail::validity_mask(column);
  if (mask.platform() != pluss::codem::Platform::CPU || mask.scalar_type() != pluss::codem::ScalarType::Bool || !mask.is_contiguous()) {
    return false;
  }
  out = reinterpret_cast<const bool*>(mask.raw_data());
  return true;
}

}  // namespace

std::int64_t detail::tick_at(const Shelf& shelf, std::int64_t row) {
  const auto& ticks = shelf.as_timeline().unsafe_ticks();
  if (ticks.is_cpu() && ticks.is_contiguous() && ticks.dim() == 1) {
    return reinterpret_cast<const std::int64_t*>(ticks.raw_data())[row];
  }
  return shelf.as_timeline().ticks()[static_cast<std::size_t>(row)];
}

std::int64_t detail::nanos_at(const Shelf& shelf, std::int64_t row) {
  return shelf.as_duration().slice(0, row, row + 1).host().front();
}

int detail::columns_equal(const Shelf& lhs, const Shelf& rhs) {
  const bool* lm = nullptr;
  const bool* rm = nullptr;
  if (lhs.size() != rhs.size() || !plain_mask_(lhs, lm) || !plain_mask_(rhs, rm)) {
    return -1;
  }
  if (lhs.kind() == ShelfKind::Series && rhs.kind() == ShelfKind::Series) {
    const auto& ls = lhs.as_series();
    const auto& rs = rhs.as_series();
    if (ls.scalar_type() != rs.scalar_type() || ls.platform() != pluss::codem::Platform::CPU || rs.platform() != pluss::codem::Platform::CPU ||
        !ls.is_contiguous() || !rs.is_contiguous()) {
      return -1;
    }
    switch (ls.scalar_type()) {
      case pluss::codem::ScalarType::Float64:
        return columns_equal_typed_<double>(lhs, rhs, lm, rm);
      case pluss::codem::ScalarType::Float32:
        return columns_equal_typed_<float>(lhs, rhs, lm, rm);
      case pluss::codem::ScalarType::Int64:
        return columns_equal_typed_<std::int64_t>(lhs, rhs, lm, rm);
      case pluss::codem::ScalarType::Int32:
        return columns_equal_typed_<std::int32_t>(lhs, rhs, lm, rm);
      default:
        return -1;
    }
  }
  if (lhs.kind() == ShelfKind::Note && rhs.kind() == ShelfKind::Note) {
    const auto& ln = lhs.as_note();
    const auto& rn = rhs.as_note();
    const auto n = lhs.size();
    for (std::int64_t r = 0; r < n; ++r) {
      const bool lv = lm == nullptr || lm[r];
      const bool rv = rm == nullptr || rm[r];
      if (lv != rv) {
        return 0;
      }
      if (lv && ln.at(r) != rn.at(r)) {
        return 0;
      }
    }
    return 1;
  }
  return -1;
}

bool detail::equal_plain_cells(const Shelf& left, const Shelf& right) {
  if (detail::same_payload(left, right)) return true;
  if (left.kind() != ShelfKind::Series || right.kind() != ShelfKind::Series || left.size() != right.size()) return false;
  if (detail::has_mask(left) || detail::has_mask(right)) return false;
  const auto l = left.as_series();
  const auto r = right.as_series();
  if (!l.is_cpu() || !r.is_cpu() || !l.is_contiguous() || !r.is_contiguous() || l.dim() != 1 || r.dim() != 1 ||
      l.scalar_type() != r.scalar_type() || l.scalar_type() == pluss::codem::ScalarType::Float64 ||
      l.scalar_type() == pluss::codem::ScalarType::Float32) {
    return false;  // a floating label would compare NaN with itself as different; those take the general route
  }
  return std::memcmp(l.raw_data(), r.raw_data(), static_cast<std::size_t>(l.numel()) * static_cast<std::size_t>(l.dtype().itemsize)) == 0;
}

bool detail::key_words(const Shelf& column, std::vector<std::uint64_t>& words) {
  if (column.kind() != ShelfKind::Series || detail::has_mask(column)) {
    return false;
  }
  const auto series = column.as_series();
  if (!series.is_cpu() || series.dim() != 1) {
    return false;
  }
  const auto cells = series.contiguous();
  const auto n = static_cast<std::size_t>(cells.numel());
  words.resize(n);
  const auto* raw = cells.raw_data();
  const auto widen = [&](auto sample) {
    using T = decltype(sample);
    const auto* x = reinterpret_cast<const T*>(raw);
    for (std::size_t i = 0; i < n; ++i) {
      if constexpr (std::is_floating_point_v<T>) {
        if (std::isnan(x[i])) {
          words[i] = 0x7ff8000000000001ULL;
        } else {
          const T v = x[i] == static_cast<T>(0) ? static_cast<T>(0) : x[i];
          std::uint64_t w = 0;
          std::memcpy(&w, &v, sizeof(T));
          words[i] = w;
        }
      } else {
        words[i] = static_cast<std::uint64_t>(static_cast<std::int64_t>(x[i]));
      }
    }
  };
  switch (cells.scalar_type()) {
    case pluss::codem::ScalarType::Bool: widen(false); return true;
    case pluss::codem::ScalarType::UInt8: widen(std::uint8_t{}); return true;
    case pluss::codem::ScalarType::UInt16: widen(std::uint16_t{}); return true;
    case pluss::codem::ScalarType::UInt32: widen(std::uint32_t{}); return true;
    case pluss::codem::ScalarType::UInt64: widen(std::uint64_t{}); return true;
    case pluss::codem::ScalarType::Int8: widen(std::int8_t{}); return true;
    case pluss::codem::ScalarType::Int16: widen(std::int16_t{}); return true;
    case pluss::codem::ScalarType::Int32: widen(std::int32_t{}); return true;
    case pluss::codem::ScalarType::Int64: widen(std::int64_t{}); return true;
    case pluss::codem::ScalarType::Float32: widen(float{}); return true;
    case pluss::codem::ScalarType::Float64: widen(double{}); return true;
    default: return false;
  }
}

bool detail::label_match_plan(const Shelf& source, const Shelf& target, std::vector<std::int64_t>& rows, std::vector<bool>& present) {
  std::vector<std::int64_t> source_ids, target_ids;
  std::int64_t groups = 0;
  if (source.kind() == ShelfKind::Series && target.kind() == ShelfKind::Series &&
      source.as_series().scalar_type() == target.as_series().scalar_type()) {
    std::vector<std::uint64_t> sw, tw;
    if (!detail::key_words(source, sw) || !detail::key_words(target, tw)) {
      return false;
    }
    detail::KeyTable table(sw.size() + tw.size());
    bool added = false;
    source_ids.resize(sw.size());
    target_ids.resize(tw.size());
    for (std::size_t i = 0; i < sw.size(); ++i) source_ids[i] = table.find_or_add(sw[i], added);
    for (std::size_t i = 0; i < tw.size(); ++i) target_ids[i] = table.find_or_add(tw[i], added);
    groups = static_cast<std::int64_t>(table.size());
  } else if (source.kind() == ShelfKind::Note && target.kind() == ShelfKind::Note && !detail::has_mask(source) && !detail::has_mask(target)) {
    std::unordered_map<std::string_view, std::int64_t> ids;
    ids.reserve(static_cast<std::size_t>(source.size() + target.size()));
    const auto& sn = source.as_note();
    const auto& tn = target.as_note();
    source_ids.resize(static_cast<std::size_t>(source.size()));
    target_ids.resize(static_cast<std::size_t>(target.size()));
    for (std::int64_t i = 0; i < source.size(); ++i) source_ids[static_cast<std::size_t>(i)] = ids.emplace(sn.at(i), static_cast<std::int64_t>(ids.size())).first->second;
    for (std::int64_t i = 0; i < target.size(); ++i) target_ids[static_cast<std::size_t>(i)] = ids.emplace(tn.at(i), static_cast<std::int64_t>(ids.size())).first->second;
    groups = static_cast<std::int64_t>(ids.size());
  } else {
    return false;
  }
  std::vector<std::int64_t> offsets(static_cast<std::size_t>(groups) + 1, 0);
  for (const auto g : source_ids) ++offsets[static_cast<std::size_t>(g) + 1];
  for (std::size_t g = 0; g < static_cast<std::size_t>(groups); ++g) offsets[g + 1] += offsets[g];
  std::vector<std::int64_t> where_rows(source_ids.size());
  {
    auto next = offsets;
    for (std::size_t row = 0; row < source_ids.size(); ++row) where_rows[static_cast<std::size_t>(next[static_cast<std::size_t>(source_ids[row])]++)] = static_cast<std::int64_t>(row);
  }
  std::vector<std::int64_t> used(static_cast<std::size_t>(groups), 0);
  rows.assign(target_ids.size(), 0);
  present.assign(target_ids.size(), false);
  for (std::size_t i = 0; i < target_ids.size(); ++i) {
    const auto g = static_cast<std::size_t>(target_ids[i]);
    if (offsets[g] + used[g] < offsets[g + 1]) {
      rows[i] = where_rows[static_cast<std::size_t>(offsets[g] + used[g]++)];
      present[i] = true;
    }
  }
  return true;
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

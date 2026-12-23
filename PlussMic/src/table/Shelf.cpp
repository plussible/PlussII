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

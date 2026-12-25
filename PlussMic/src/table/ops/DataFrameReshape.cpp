#include "table/DataFrame.h"
#include "CodeM/core/TypePromotion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <utility>
#include <vector>


#include "pluss/coden/note_factory.h"
#include "table/display/Display.h"
#include <pluss/tils/kit/output.h>

namespace pluss::table {

namespace {

std::string unique_feature_name(std::string candidate,
                                std::unordered_set<std::string>& seen,
                                std::int64_t row_index) {
  if (candidate.empty()) {
    candidate = pluss::tils::OutputEngine::format("cs_{}", row_index);
  }
  if (seen.insert(candidate).second) {
    return candidate;
  }

  auto base = candidate;
  std::int64_t suffix = 1;
  while (true) {
    auto probe = pluss::tils::OutputEngine::format("{}_{}", base, suffix++);
    if (seen.insert(probe).second) {
      return probe;
    }
  }
}

pluss::Note note_from_strings(const std::vector<std::string>& values) {
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(values.size())};
  return pluss::make_note(values, shape);
}

pluss::codem::Platform reshape_shelf_platform(const Shelf& shelf) {
  switch (shelf.kind()) {
    case ShelfKind::Series:
      return shelf.as_series().platform();
    case ShelfKind::Timeline:
      return shelf.as_timeline().epoch_nanos().platform();
    case ShelfKind::Duration:
    case ShelfKind::Note:
      return pluss::codem::Platform::CPU;
  }
  PLUSS_FAIL("DataFrame::lengthen: unsupported Shelf kind");
}

pluss::Series reshape_validity(
    const std::vector<Shelf>& blocks,
    const pluss::codem::Platform platform) {
  std::vector<pluss::Series> masks;
  masks.reserve(blocks.size());
  for (const auto& block : blocks) {
    auto mask = detail::has_mask(block)
        ? *detail::validity_mask(block)
        : pluss::series::ones(
              {block.size()},
              pluss::codem::ScalarType::Bool,
              platform);
    if (mask.platform() != platform) {
      mask = mask.to(platform);
    }
    masks.push_back(std::move(mask));
  }
  std::vector<pluss::Series> tail(masks.begin() + 1, masks.end());
  return masks.front().unite(tail, 0);
}

Shelf concatenate_reshape_shelves(const std::vector<Shelf>& blocks, std::string_view where = "DataFrame::lengthen") {
  PLUSS_CHECK(!blocks.empty(), std::string(where) + ": no value features selected");
  const auto kind = blocks.front().kind();
  const auto platform = reshape_shelf_platform(blocks.front());
  const bool any_missing = std::any_of(
      blocks.begin(),
      blocks.end(),
      [](const Shelf& block) { return detail::has_mask(block); });
  for (const auto& block : blocks) {
    PLUSS_CHECK(
        block.kind() == kind,
        std::string(where) + ": value features must use the same Shelf kind");
    PLUSS_CHECK(
        reshape_shelf_platform(block) == platform,
        std::string(where) + ": value features must use the same platform");
  }

  Shelf output;
  switch (kind) {
    case ShelfKind::Series: {
      const auto dtype = blocks.front().as_series().scalar_type();
      std::vector<pluss::Series> tail;
      tail.reserve(blocks.size() - 1);
      for (std::size_t i = 1; i < blocks.size(); ++i) {
        PLUSS_CHECK(
            blocks[i].as_series().scalar_type() == dtype,
            std::string(where) + ": numeric value features must use the same dtype");
        tail.push_back(blocks[i].as_series());
      }
      output = Shelf(blocks.front().as_series().unite(tail, 0));
      break;
    }
    case ShelfKind::Note: {
      std::vector<std::string> values;
      values.reserve(static_cast<std::size_t>(
          blocks.front().size() * static_cast<std::int64_t>(blocks.size())));
      for (const auto& block : blocks) {
        for (const auto value : block.as_note().vector()) {
          values.emplace_back(value);
        }
      }
      output = Shelf(pluss::make_note(values));
      break;
    }
    case ShelfKind::Timeline: {
      auto values = blocks.front().as_timeline();
      for (std::size_t i = 1; i < blocks.size(); ++i) {
        values = values.concat(blocks[i].as_timeline());
      }
      output = Shelf(values);
      break;
    }
    case ShelfKind::Duration: {
      std::vector<std::int64_t> values;
      for (const auto& block : blocks) {
        const auto host = block.as_duration().host();
        values.insert(values.end(), host.begin(), host.end());
      }
      output = Shelf(pluss::duration::nanos(values));
      break;
    }
  }
  return any_missing
      ? detail::with_mask(output, reshape_validity(blocks, platform))
      : output;
}

std::string normalize_case_label(std::string raw) {
  if (raw.empty()) return raw;
  char* end = nullptr;
  const auto parsed = std::strtod(raw.c_str(), &end);
  if (end != nullptr && *end == '\0' && std::isfinite(parsed) && std::floor(parsed) == parsed) {
    return pluss::tils::OutputEngine::format("{:.0f}", parsed);
  }
  return raw;
}

std::string case_label_from_axis(const Shelf& axis, std::int64_t row) {
  if (!detail::valid_at(axis, row)) {
    return {};
  }
  switch (axis.kind()) {
    case ShelfKind::Series: {
      const auto& s = axis.as_series();
      switch (s.scalar_type()) {
        case pluss::codem::ScalarType::Bool:
          return s.host<bool>()[static_cast<std::size_t>(row)] ? "true" : "false";
        case pluss::codem::ScalarType::Int8:
        case pluss::codem::ScalarType::Int16:
        case pluss::codem::ScalarType::Int32:
        case pluss::codem::ScalarType::Int64:
          return pluss::tils::OutputEngine::format("{}", s.slice(0, row, row + 1).host<std::int64_t>()[0]);
        case pluss::codem::ScalarType::UInt8:
        case pluss::codem::ScalarType::UInt16:
        case pluss::codem::ScalarType::UInt32:
        case pluss::codem::ScalarType::UInt64:
          return pluss::tils::OutputEngine::format("{}", s.slice(0, row, row + 1).host<std::uint64_t>()[0]);
        case pluss::codem::ScalarType::Float16:
        case pluss::codem::ScalarType::BFloat16:
        case pluss::codem::ScalarType::Float32:
        case pluss::codem::ScalarType::Float64: {
          const auto value = s.slice(0, row, row + 1).host<double>()[0];
          if (std::isfinite(value) && std::floor(value) == value) {
            return pluss::tils::OutputEngine::format("{:.0f}", value);
          }
          return pluss::tils::OutputEngine::format("{}", value);
        }
        default:
          return std::string(axis.cast().note().as_note().at(row));
      }
    }
    case ShelfKind::Note:
      return normalize_case_label(std::string(axis.as_note().at(row)));
    case ShelfKind::Timeline:
      return pluss::tils::OutputEngine::format("{}", detail::tick_at(axis, row));
    case ShelfKind::Duration:
      return pluss::tils::OutputEngine::format("{}", detail::nanos_at(axis, row));
  }
  PLUSS_FAIL("DataFrame::lengthen: unsupported case-label kind");
}

std::string axis_value_key(const Shelf& values, std::int64_t row) {
  return detail::valid_at(values, row) ? case_label_from_axis(values, row) : std::string("NULL");
}

} // namespace

// Cases become features and features become cases. Values keep their type
// (numbers promoted to one dtype) and a null stays null. A feature holds one
// kind, so features of different kinds cannot be transposed: a case would
// become a feature mixing kinds (a Registry holds mixed kinds).
DataFrameView DataFrame::transpose(bool render) const {
  const auto rows = ncases();
  const auto cols = nfeatures();

  std::vector<Shelf> blocks;
  blocks.reserve(features().size());
  for (const auto& name : features()) blocks.push_back(this->features(name).clear_labels());
  const bool one_kind = std::all_of(blocks.begin(), blocks.end(),
                                    [&](const Shelf& b) { return b.kind() == blocks.front().kind(); });
  if (!one_kind) {
    const auto names = features();
    std::size_t other = 0;
    while (blocks[other].kind() == blocks.front().kind()) ++other;
    PLUSS_FAIL("DataFrame::transpose: feature '" + names[other] + "' holds " +
               std::string(shelf_kind_name(blocks[other].kind())) + " values and '" + names.front() + "' holds " +
               std::string(shelf_kind_name(blocks.front().kind())) +
               "; a transposed feature would mix kinds. Transpose features of one kind, or use a Registry for "
               "mixed kinds");
  }
  if (!blocks.empty() && blocks.front().kind() == ShelfKind::Series) {
    auto dtype = blocks.front().as_series().scalar_type();
    for (const auto& b : blocks) dtype = pluss::codem::promote_types(dtype, b.as_series().scalar_type());
    for (auto& b : blocks)
      if (b.as_series().scalar_type() != dtype) b = b.astype(dtype);
  }

  std::unordered_set<std::string> used_names;
  used_names.reserve(static_cast<std::size_t>(std::max<std::int64_t>(8, rows * 2)));
  std::vector<std::pair<std::string, Shelf>> out_cols;
  out_cols.reserve(static_cast<std::size_t>(rows));
  if (cols > 0) {
    // One column-major run of every feature; output feature r takes row r of each.
    const auto cells = concatenate_reshape_shelves(blocks);
    std::vector<std::int64_t> at(static_cast<std::size_t>(cols));
    for (std::int64_t r = 0; r < rows; ++r) {
      auto feature_name = normalize_case_label(case_label_from_axis(caselbl(), r));
      feature_name = unique_feature_name(std::move(feature_name), used_names, r);
      for (std::int64_t c = 0; c < cols; ++c) at[static_cast<std::size_t>(c)] = c * rows + r;
      out_cols.emplace_back(std::move(feature_name), cells.take(at));
    }
  }

  Shelf out_cases(note_from_strings(features()));
  auto out = DataFrame(std::move(out_cols), std::move(out_cases));
  return DataFrameView(std::move(out), render, "transpose", title());
}

namespace {
// The text column that holds each of `names` for `repeat` consecutive cases, in order (n names make n * repeat cells).
Shelf repeated_names_(const std::vector<std::string>& names, std::int64_t repeat) {
  // The text of the names is written once; every case points at it, so the cells cost one offset each and no copy of the text.
  std::vector<char> arena;
  std::vector<std::pair<std::size_t, std::size_t>> own;
  own.reserve(names.size());
  for (const auto& name : names) {
    own.emplace_back(arena.size(), name.size());
    arena.insert(arena.end(), name.begin(), name.end());
  }
  std::vector<std::pair<std::size_t, std::size_t>> spans(names.size() * static_cast<std::size_t>(repeat));
  for (std::size_t block = 0; block < names.size(); ++block) {
    std::fill(spans.begin() + static_cast<std::ptrdiff_t>(block) * repeat, spans.begin() + static_cast<std::ptrdiff_t>(block + 1) * repeat, own[block]);
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(spans.size())};
  return Shelf(pluss::coden::ops_internal::note_from_utf8_packed(std::move(arena), std::move(spans),
                                                                  std::span<const std::int64_t>(shape.data(), shape.size())));
}

}  // namespace

// A case axis that is only the default numbering 0..n-1 names nothing; any other axis holds labels worth keeping.
bool keeps_labels(const Shelf& cases) {
  if (cases.size() == 0) return false;
  if (cases.kind() != ShelfKind::Series || cases.as_series().scalar_type() != pluss::codem::ScalarType::Int64) return true;
  const auto values = cases.as_series().items<std::int64_t>();
  for (std::size_t i = 0; i < values.size(); ++i)
    if (values[i] != static_cast<std::int64_t>(i)) return true;
  return false;
}

DataFrame DataFrame::append(const DataFrame& other) const {
  const auto names = features();
  const auto theirs = other.features();
  PLUSS_CHECK(names.size() == theirs.size(), "DataFrame::append: both frames must have the same features");
  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(names.size());
  for (const auto& name : names) {
    PLUSS_CHECK(std::find(theirs.begin(), theirs.end(), name) != theirs.end(),
                "DataFrame::append: the other frame has no feature " + name);
    columns.emplace_back(name, concatenate_reshape_shelves({features(name), other.features(name)}, "DataFrame::append"));
  }
  // Labelled cases keep their labels, left then right, as in extend. When either frame has no labels of its own the result has the
  // default numbering, since half a set of labels would name only some of its cases.
  const auto left_labels = case_labels_();
  const auto right_labels = other.case_labels_();
  if (!keeps_labels(left_labels) || !keeps_labels(right_labels) || left_labels.kind() != right_labels.kind())
    return DataFrame(std::move(columns)).title(title());
  return DataFrame(std::move(columns), left_labels.append(right_labels)).title(title());
}

DataFrame DataFrame::lengthen(
    pluss::msharp::RangeView::Of<std::string_view> id_features,
    pluss::msharp::RangeView::Of<std::string_view> value_features,
    std::string feature_name,
    std::string value_name,
    const bool fresh_cases) const {
  PLUSS_CHECK(defined(), "DataFrame::lengthen: frame is undefined");
  PLUSS_CHECK(!feature_name.empty(), "DataFrame::lengthen: feature_name cannot be empty");
  PLUSS_CHECK(!value_name.empty(), "DataFrame::lengthen: value_name cannot be empty");
  PLUSS_CHECK(
      feature_name != value_name,
      "DataFrame::lengthen: feature_name and value_name must differ");

  std::vector<std::string> ids;
  ids.reserve(id_features.size());
  std::unordered_set<std::string> selected;
  selected.reserve(features().size() + 2);
  for (const auto id : id_features) {
    const std::string name(id);
    PLUSS_CHECK(has_feature(name), "DataFrame::lengthen: unknown id feature '" + name + "'");
    PLUSS_CHECK(selected.insert(name).second,
                "DataFrame::lengthen: duplicate id feature '" + name + "'");
    ids.push_back(name);
  }

  std::vector<std::string> values;
  values.reserve(value_features.size());
  if (value_features.empty()) {
    for (const auto& name : features()) {
      if (!selected.contains(name)) {
        values.push_back(name);
      }
    }
  } else {
    for (const auto value : value_features) {
      const std::string name(value);
      PLUSS_CHECK(has_feature(name), "DataFrame::lengthen: unknown value feature '" + name + "'");
      PLUSS_CHECK(!selected.contains(name),
                  "DataFrame::lengthen: a feature cannot be both id and value: '" + name + "'");
      PLUSS_CHECK(
          std::find(values.begin(), values.end(), name) == values.end(),
          "DataFrame::lengthen: duplicate value feature '" + name + "'");
      values.push_back(name);
    }
  }
  PLUSS_CHECK(!values.empty(), "DataFrame::lengthen: no value features selected");
  PLUSS_CHECK(!selected.contains(feature_name) && !selected.contains(value_name),
              "DataFrame::lengthen: output names collide with id features");

  const auto block_count = static_cast<std::int64_t>(values.size());
  std::vector<std::int64_t> tiled_rows(
      static_cast<std::size_t>(ncases() * block_count));
  for (std::int64_t block = 0; block < block_count; ++block) {
    std::iota(
        tiled_rows.begin() + block * ncases(),
        tiled_rows.begin() + (block + 1) * ncases(),
        std::int64_t{0});
  }

  std::vector<std::pair<std::string, Shelf>> output;
  output.reserve(ids.size() + 2);
  for (const auto& id : ids) {
    output.emplace_back(id, features(id).take(tiled_rows));
  }

  // The names of the value features, each repeated once for every case: the few names are taken by block, not copied case by case.
  output.emplace_back(feature_name, repeated_names_(values, ncases()));

  std::vector<Shelf> value_blocks;
  value_blocks.reserve(values.size());
  for (const auto& name : values) {
    value_blocks.push_back(features(name));
  }
  output.emplace_back(value_name, concatenate_reshape_shelves(value_blocks));

  Shelf output_cases = fresh_cases
      ? Shelf(pluss::series::arange(
            0.0,
            static_cast<double>(tiled_rows.size()),
            1.0,
            pluss::codem::ScalarType::Int64,
            pluss::codem::Platform::CPU))
      : caselbl().take(tiled_rows);
  return DataFrame(std::move(output), output_cases).title(title());
}

DataFrame DataFrame::stack(std::string feature_name,
                           std::string value_name) const {
  PLUSS_CHECK(defined(), "DataFrame::stack: frame is undefined");
  PLUSS_CHECK(!feature_name.empty(), "DataFrame::stack: feature_name cannot be empty");
  PLUSS_CHECK(!value_name.empty(), "DataFrame::stack: value_name cannot be empty");
  PLUSS_CHECK(feature_name != value_name,
              "DataFrame::stack: feature_name and value_name must differ");
  PLUSS_CHECK(nfeatures() > 0, "DataFrame::stack: expected at least one feature");

  std::vector<std::string> case_level_names;
  std::vector<Shelf> case_level_values;
  if (has_caselbls()) {
    case_level_names = caselbls();
    case_level_values.reserve(case_level_names.size());
    for (const auto& name : case_level_names) {
      case_level_values.push_back(caselbl(name));
    }
  } else {
    case_level_names.push_back("case");
    case_level_values.push_back(caselbl());
  }

  std::unordered_set<std::string> output_names;
  output_names.reserve(case_level_names.size() + 2);
  for (const auto& name : case_level_names) {
    PLUSS_CHECK(output_names.insert(name).second,
                "DataFrame::stack: duplicate case level name '" + name + "'");
  }
  PLUSS_CHECK(output_names.insert(feature_name).second,
              "DataFrame::stack: feature_name collides with a case level");
  PLUSS_CHECK(output_names.insert(value_name).second,
              "DataFrame::stack: value_name collides with a case level or feature-name output");

  const auto block_count = nfeatures();
  std::vector<std::int64_t> tiled_rows(
      static_cast<std::size_t>(ncases() * block_count));
  for (std::int64_t block = 0; block < block_count; ++block) {
    std::iota(
        tiled_rows.begin() + block * ncases(),
        tiled_rows.begin() + (block + 1) * ncases(),
        std::int64_t{0});
  }

  std::vector<std::pair<std::string, Shelf>> output;
  output.reserve(case_level_names.size() + 2);
  for (std::size_t i = 0; i < case_level_names.size(); ++i) {
    output.emplace_back(case_level_names[i], case_level_values[i].take(tiled_rows));
  }

  // The names of the value features, each repeated once for every case: the few names are taken by block, not copied case by case.
  output.emplace_back(feature_name, repeated_names_(features(), ncases()));

  std::vector<Shelf> value_blocks;
  value_blocks.reserve(features().size());
  for (const auto& name : features()) {
    value_blocks.push_back(this->features(name));
  }
  output.emplace_back(value_name, concatenate_reshape_shelves(value_blocks));

  auto out = DataFrame(std::move(output));
  std::vector<std::string> case_features = case_level_names;
  case_features.push_back(feature_name);
  SetLabelOptions options;
  options.features = std::move(case_features);
  options.drop = true;
  options.verify = false;
  options.sort = false;
  return out.labels().set(options).title(title());
}

DataFrame DataFrame::unstack(const UnstackOptions& options) const {
  PLUSS_CHECK(defined(), "DataFrame::unstack: frame is undefined");
  PLUSS_CHECK(has_caselbls(), "DataFrame::unstack: current DataFrame has no case labels");
  PLUSS_CHECK(!options.label.empty(), "DataFrame::unstack: label cannot be empty");
  PLUSS_CHECK(ncases() > 0, "DataFrame::unstack: cannot unstack an empty frame");

  const auto all_levels = caselbls();
  PLUSS_CHECK(std::find(all_levels.begin(), all_levels.end(), options.label) != all_levels.end(),
              "DataFrame::unstack: unknown case label '" + options.label + "'");

  std::vector<std::string> remaining_levels;
  remaining_levels.reserve(all_levels.size());
  for (const auto& name : all_levels) {
    if (name != options.label) {
      remaining_levels.push_back(name);
    }
  }

  const auto pivot_values = caselbl(options.label);
  std::vector<Shelf> remaining_values;
  remaining_values.reserve(remaining_levels.size());
  for (const auto& name : remaining_levels) {
    remaining_values.push_back(caselbl(name));
  }

  std::vector<std::string> row_keys;
  std::vector<std::int64_t> first_rows;
  std::unordered_map<std::string, std::size_t> row_index;
  std::vector<std::string> column_keys;
  std::unordered_map<std::string, std::size_t> column_index;
  row_index.reserve(static_cast<std::size_t>(ncases()));
  const auto n_cases = static_cast<std::size_t>(ncases());
  std::vector<std::size_t> row_id(n_cases), column_id(n_cases);

  for (std::int64_t row = 0; row < ncases(); ++row) {
    std::string row_key;
    if (remaining_values.empty()) {
      row_key = "__all__";
    } else {
      for (const auto& values : remaining_values) {
        row_key += axis_value_key(values, row);
        row_key.append("\x1E", 1);
      }
    }
    const auto [row_it, row_inserted] = row_index.emplace(row_key, row_keys.size());
    if (row_inserted) {
      row_keys.push_back(row_key);
      first_rows.push_back(row);
    }

    const auto col_key = axis_value_key(pivot_values, row);
    const auto [col_it, col_inserted] = column_index.emplace(col_key, column_keys.size());
    if (col_inserted) {
      column_keys.push_back(col_key);
    }
    row_id[static_cast<std::size_t>(row)] = row_it->second;
    column_id[static_cast<std::size_t>(row)] = col_it->second;
  }

  // The output columns come in the order of the pivoted values, sorted when asked; `rank` maps the first-seen number of a pivoted value to its place.
  std::vector<std::size_t> column_order(column_keys.size());
  std::iota(column_order.begin(), column_order.end(), std::size_t{0});
  if (options.sort) {
    std::stable_sort(column_order.begin(), column_order.end(),
                     [&](std::size_t a, std::size_t b) { return column_keys[a] < column_keys[b]; });
  }
  std::vector<std::size_t> rank(column_order.size());
  for (std::size_t place = 0; place < column_order.size(); ++place) {
    rank[column_order[place]] = place;
  }

  // grid[row * columns + place] is the source row of that cell, or -1 when the combination never occurs.
  const auto n_rows = row_keys.size();
  const auto n_columns = column_keys.size();
  std::vector<std::int64_t> grid(n_rows * n_columns, -1);
  for (std::size_t row = 0; row < n_cases; ++row) {
    auto& slot = grid[row_id[row] * n_columns + rank[column_id[row]]];
    PLUSS_CHECK(slot < 0, "DataFrame::unstack: duplicate cells found; aggregate before unstacking");
    slot = static_cast<std::int64_t>(row);
  }

  std::vector<std::pair<std::string, Shelf>> output;
  output.reserve(remaining_levels.size() + features().size() * n_columns);
  for (std::size_t i = 0; i < remaining_levels.size(); ++i) {
    output.emplace_back(remaining_levels[i], remaining_values[i].take(first_rows));
  }

  const bool multi_value = nfeatures() > 1;
  std::unordered_set<std::string> out_names;
  for (const auto& level_name : remaining_levels) {
    out_names.insert(level_name);
  }

  for (const auto& value_feature : features()) {
    const auto source = features(value_feature);
    PLUSS_CHECK(source.size() > 0, "DataFrame::unstack: cannot infer null payload from an empty feature");
    for (std::size_t place = 0; place < n_columns; ++place) {
      // One take per output column: the cells that never occur read row 0 and are then marked missing.
      std::vector<std::int64_t> rows_of_column(n_rows);
      std::vector<bool> present(n_rows);
      bool all_present = true;
      for (std::size_t row = 0; row < n_rows; ++row) {
        const auto at = grid[row * n_columns + place];
        present[row] = at >= 0;
        all_present = all_present && at >= 0;
        rows_of_column[row] = at >= 0 ? at : 0;
      }
      auto column = source.take(rows_of_column);
      if (!all_present) {
        const auto present_mask = pluss::make_series(present);
        column = detail::with_mask(
            column, detail::has_mask(column) ? detail::validity_mask(column)->logical_and(present_mask) : present_mask);
      }
      auto out_name = multi_value
          ? value_feature + options.separator + column_keys[column_order[place]]
          : column_keys[column_order[place]];
      if (out_name.empty()) {
        out_name = multi_value ? value_feature : options.label;
      }
      PLUSS_CHECK(out_names.insert(out_name).second,
                  "DataFrame::unstack: duplicate output feature '" + out_name + "'");
      output.emplace_back(std::move(out_name), std::move(column));
    }
  }

  auto out = DataFrame(std::move(output));
  if (!remaining_levels.empty()) {
    SetLabelOptions set_options;
    set_options.features = remaining_levels;
    set_options.drop = options.drop;
    set_options.verify = false;
    set_options.sort = false;
    out = out.labels().set(set_options);
  }
  return out.title(title());
}

} // namespace pluss::table

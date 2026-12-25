namespace {

std::string group_owned_name_(std::string_view value) {
  return std::string(value.data(), value.size());
}

pluss::Series group_bool_mask_(const std::vector<bool>& values,
                               pluss::codem::Platform platform = pluss::codem::Platform::CPU) {
  auto out = pluss::series::empty(
      {static_cast<std::int64_t>(values.size())},
      pluss::codem::ScalarType::Bool,
      platform);
  auto* raw = reinterpret_cast<bool*>(out.raw_data());
  for (std::size_t i = 0; i < values.size(); ++i) {
    raw[i] = values[i];
  }
  return out;
}

pluss::Series group_i64_series_(const std::vector<std::int64_t>& values,
                                pluss::codem::Platform platform = pluss::codem::Platform::CPU) {
  auto out = pluss::series::empty(
      {static_cast<std::int64_t>(values.size())},
      pluss::codem::ScalarType::Int64,
      platform);
  if (!values.empty()) {
    std::memcpy(out.raw_data(), values.data(), values.size() * sizeof(std::int64_t));
  }
  return out;
}

Shelf group_i64_shelf_(const std::vector<std::int64_t>& values) {
  return Shelf(group_i64_series_(values));
}

Shelf group_f64_shelf_(const std::vector<double>& values,
                         const std::vector<bool>& valid = {}) {
  auto out = pluss::series::empty(
      {static_cast<std::int64_t>(values.size())},
      pluss::codem::ScalarType::Float64);
  if (!values.empty()) {
    std::memcpy(out.raw_data(), values.data(), values.size() * sizeof(double));
  }
  if (valid.empty()) {
    return Shelf(out);
  }
  return detail::with_mask(Shelf(out), group_bool_mask_(valid));
}

Shelf group_note_shelf_(const std::vector<std::string>& values,
                          const std::vector<bool>& valid = {}) {
  std::vector<std::string_view> views;
  views.reserve(values.size());
  for (const auto& value : values) {
    views.push_back(value);
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(views.size())};
  auto out = Shelf(pluss::coden::ops_internal::note_from_utf8(
      std::span<const std::string_view>(views.data(), views.size()),
      std::span<const std::int64_t>(shape.data(), shape.size())));
  if (!valid.empty()) {
    out = detail::with_mask(out, group_bool_mask_(valid));
  }
  return out;
}

pluss::Timeline group_rebuild_timeline_like_(const pluss::Timeline& reference,
                                             const std::vector<std::int64_t>& ticks) {
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(ticks.size())};
  auto out = pluss::codeh::ops_internal::timeline_from_epoch_nanos(
      std::span<const std::int64_t>(ticks.data(), ticks.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
  out.unsafe_tz_name() = std::string(reference.tz());
  return out;
}

pluss::codem::Platform group_shelf_platform_(const Shelf& value) {
  switch (value.kind()) {
    case ShelfKind::Series:
      return value.as_series().platform();
    case ShelfKind::Timeline:
      return value.as_timeline().epoch_nanos().platform();
    case ShelfKind::Duration:
    case ShelfKind::Note:
      return pluss::codem::Platform::CPU;
  }
  return pluss::codem::Platform::CPU;
}

std::string group_key_name_(std::size_t index, const Shelf& key) {
  if (key.named() && !key.name().empty()) {
    return key.name();
  }
  return index == 0 ? std::string("key") : pluss::tils::OutputEngine::format("key_{}", index + 1);
}

// Combines a key's hash into a row's hash. The result is finalized so its low bits depend on every bit of the value: whole-day
// timestamps and other multiples of a power of two share their low bits, and a table that picks its bucket from those bits
// would otherwise put every such key in a few buckets.
std::size_t group_hash_mix_(std::size_t seed, std::size_t value) {
  std::uint64_t mixed = seed ^ (value + 0x9e3779b97f4a7c15ULL + (seed << 6U) + (seed >> 2U));
  mixed ^= mixed >> 33U;
  mixed *= 0xff51afd7ed558ccdULL;
  mixed ^= mixed >> 33U;
  mixed *= 0xc4ceb9fe1a85ec53ULL;
  mixed ^= mixed >> 33U;
  return static_cast<std::size_t>(mixed);
}

constexpr std::size_t kGroupNullHash_ = 0x9ae16a3b2f90404fULL;

int group_compare_key_rows_(std::span<const Shelf> keys,
                            std::int64_t lhs_row,
                            std::int64_t rhs_row,
                            bool nulls_last = true) {
  for (const auto& key : keys) {
    const auto cmp = detail::compare_rows(key, lhs_row, rhs_row, nulls_last);
    if (cmp != 0) {
      return cmp;
    }
  }
  return 0;
}

std::vector<std::size_t> prepare_group_row_hashes_(std::span<const Shelf> keys,
                                                   std::int64_t nrows) {
  std::vector<std::size_t> row_hashes(static_cast<std::size_t>(nrows), 0);
  for (const auto& key : keys) {
    switch (key.kind()) {
      case ShelfKind::Note: {
        const auto& note = key.as_note();
        for (std::int64_t row = 0; row < nrows; ++row) {
          const auto idx = static_cast<std::size_t>(row);
          row_hashes[idx] = group_hash_mix_(
              row_hashes[idx],
              detail::valid_at(key, row)
                  ? std::hash<std::string_view>{}(note.at(row))
                  : kGroupNullHash_);
        }
        break;
      }
      case ShelfKind::Timeline: {
        const auto ticks = key.as_timeline().epoch_nanos();
        const auto* raw = reinterpret_cast<const std::int64_t*>(ticks.raw_data());
        for (std::int64_t row = 0; row < nrows; ++row) {
          const auto idx = static_cast<std::size_t>(row);
          row_hashes[idx] = group_hash_mix_(
              row_hashes[idx],
              detail::valid_at(key, row)
                  ? std::hash<std::int64_t>{}(raw[idx])
                  : kGroupNullHash_);
        }
        break;
      }
      case ShelfKind::Duration: {
        const auto nanos = key.as_duration().host();
        for (std::int64_t row = 0; row < nrows; ++row) {
          const auto idx = static_cast<std::size_t>(row);
          row_hashes[idx] = group_hash_mix_(
              row_hashes[idx],
              detail::valid_at(key, row)
                  ? std::hash<std::int64_t>{}(nanos[idx])
                  : kGroupNullHash_);
        }
        break;
      }
      case ShelfKind::Series: {
        const auto series = key.as_series();
        switch (series.scalar_type()) {
          case pluss::codem::ScalarType::Bool: {
            const auto* raw = reinterpret_cast<const bool*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::uint8_t>{}(raw[idx] ? 1U : 0U)
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::Int8: {
            const auto* raw = reinterpret_cast<const std::int8_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::int8_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::UInt8: {
            const auto* raw = reinterpret_cast<const std::uint8_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::uint8_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::Int16: {
            const auto* raw = reinterpret_cast<const std::int16_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::int16_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::UInt16: {
            const auto* raw = reinterpret_cast<const std::uint16_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::uint16_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::Int32: {
            const auto* raw = reinterpret_cast<const std::int32_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::int32_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::UInt32: {
            const auto* raw = reinterpret_cast<const std::uint32_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::uint32_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::Int64: {
            const auto* raw = reinterpret_cast<const std::int64_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::int64_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::UInt64: {
            const auto* raw = reinterpret_cast<const std::uint64_t*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::uint64_t>{}(raw[idx])
                      : kGroupNullHash_);
            }
            break;
          }
          case pluss::codem::ScalarType::Float32: {
            const auto* raw = reinterpret_cast<const float*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              if (!detail::valid_at(key, row)) {
                row_hashes[idx] = group_hash_mix_(row_hashes[idx], kGroupNullHash_);
                continue;
              }
              std::uint32_t bits = 0;
              std::memcpy(&bits, raw + idx, sizeof(bits));
              row_hashes[idx] = group_hash_mix_(row_hashes[idx], std::hash<std::uint32_t>{}(bits));
            }
            break;
          }
          case pluss::codem::ScalarType::Float64: {
            const auto* raw = reinterpret_cast<const double*>(series.raw_data());
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              if (!detail::valid_at(key, row)) {
                row_hashes[idx] = group_hash_mix_(row_hashes[idx], kGroupNullHash_);
                continue;
              }
              std::uint64_t bits = 0;
              std::memcpy(&bits, raw + idx, sizeof(bits));
              row_hashes[idx] = group_hash_mix_(row_hashes[idx], std::hash<std::uint64_t>{}(bits));
            }
            break;
          }
          default:
            for (std::int64_t row = 0; row < nrows; ++row) {
              const auto idx = static_cast<std::size_t>(row);
              row_hashes[idx] = group_hash_mix_(
                  row_hashes[idx],
                  detail::valid_at(key, row)
                      ? std::hash<std::string>{}(shelf_scalar_string_at(key, row))
                      : kGroupNullHash_);
            }
            break;
        }
        break;
      }
    }
  }
  return row_hashes;
}

using GroupState_ = detail::GroupStateCache;

struct GroupFactorization_ {
  std::vector<bool> included{};
  bool all_included{true};
  std::vector<std::int64_t> included_rows{};
  std::vector<std::int64_t> group_ids{};
  std::vector<std::int64_t> included_group_ids{};
  std::vector<std::int64_t> first_rows{};
  std::int64_t ngroups{0};
  std::vector<std::int64_t> order{};
  std::vector<std::int64_t> order_positions{};
  std::vector<std::int64_t> ordered_first_rows{};
  std::vector<std::int64_t> broadcast_positions{};
  std::vector<std::int64_t> group_offsets{};
  std::vector<std::int64_t> grouped_rows{};
};

// Rows per group when no value cell is missing: the group sizes are already known from the factorization, so they are read
// from the offsets and not counted again row by row. Indexed by group id, as the scatter-add count is.
pluss::Series group_sizes_series_(const GroupState_& state) {
  std::vector<double> sizes(static_cast<std::size_t>(state.ngroups), 0.0);
  for (std::int64_t group = 0; group < state.ngroups; ++group) {
    const auto pos = static_cast<std::size_t>(state.order_positions[static_cast<std::size_t>(group)]);
    sizes[static_cast<std::size_t>(group)] = static_cast<double>(state.group_offsets[pos + 1] - state.group_offsets[pos]);
  }
  return pluss::make_series(sizes);
}

Shelf group_count_shelf_(const GroupState_& state,
                           std::optional<Shelf> value = std::nullopt);
Shelf group_ndistinct_shelf_(const Shelf& value, const GroupState_& state);
Shelf group_note_mode_shelf_(const Shelf& value, const GroupState_& state);
Shelf group_temporal_shelf_(const Shelf& value,
                              const GroupState_& state,
                              GroupOp op);
Shelf group_numeric_shelf_(const Shelf& value,
                             const GroupState_& state,
                             GroupOp op);
Shelf reorder_group_shelf_(const Shelf& value, const GroupState_& state);

template <class Token>
struct GroupDistinctKey_ {
  std::int64_t group_id{};
  Token token{};

  bool operator==(const GroupDistinctKey_& other) const {
    return group_id == other.group_id && token == other.token;
  }
};

template <class Token>
struct GroupDistinctKeyHash_ {
  std::size_t operator()(const GroupDistinctKey_<Token>& key) const {
    const auto lhs = std::hash<std::int64_t>{}(key.group_id);
    const auto rhs = std::hash<Token>{}(key.token);
    return lhs ^ (rhs + 0x9e3779b97f4a7c15ULL + (lhs << 6U) + (lhs >> 2U));
  }
};

template <class TokenFn>
Shelf group_ndistinct_tokens_(const GroupState_& state,
                               const Shelf* value,
                               TokenFn&& token_at) {
  using Token = std::decay_t<decltype(token_at(std::declval<std::int64_t>()))>;

  std::vector<std::int64_t> counts(static_cast<std::size_t>(state.ngroups), 0);
  if constexpr (!std::is_integral_v<Token>) {
    std::unordered_set<GroupDistinctKey_<Token>, GroupDistinctKeyHash_<Token>> seen;
    seen.reserve(static_cast<std::size_t>(
        std::max<std::int64_t>(16, static_cast<std::int64_t>(state.included_rows.size()))));
    for (std::size_t i = 0; i < state.included_rows.size(); ++i) {
      const auto row = state.included_rows[i];
      if (value != nullptr && !detail::valid_at(*value, row)) {
        continue;
      }
      const auto group_id = state.included_group_ids[i];
      if (seen.insert(GroupDistinctKey_<Token>{.group_id = group_id, .token = token_at(row)}).second) {
        ++counts[static_cast<std::size_t>(group_id)];
      }
    }
    return reorder_group_shelf_(group_i64_shelf_(counts), state);
  } else {
  // Each value gets a code in a flat table; a (group, code) pair is one 64-bit key in a second table, and the first time a pair
  // appears it adds one to the count of its group.
  detail::KeyTable codes, pairs;
  std::vector<std::int64_t> row_code(state.included_rows.size(), -1);
  for (std::size_t i = 0; i < state.included_rows.size(); ++i) {
    const auto row = state.included_rows[i];
    if (value != nullptr && !detail::valid_at(*value, row)) {
      continue;
    }
    bool added = false;
    row_code[i] = codes.find_or_add(static_cast<std::uint64_t>(token_at(row)), added);
  }
  const auto ncodes = static_cast<std::uint64_t>(std::max<std::size_t>(1, codes.size()));
  for (std::size_t i = 0; i < state.included_rows.size(); ++i) {
    if (row_code[i] < 0) {
      continue;
    }
    const auto group_id = state.included_group_ids[i];
    bool added = false;
    pairs.find_or_add(static_cast<std::uint64_t>(group_id) * ncodes + static_cast<std::uint64_t>(row_code[i]), added);
    if (added) {
      ++counts[static_cast<std::size_t>(group_id)];
    }
  }
  return reorder_group_shelf_(group_i64_shelf_(counts), state);
  }
}

Shelf group_ndistinct_series_shelf_(const pluss::Series& series,
                                      const GroupState_& state,
                                      const Shelf* value) {
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Bool: {
      const auto* raw = reinterpret_cast<const bool*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint8_t {
        return raw[static_cast<std::size_t>(row)] ? 1U : 0U;
      });
    }
    case pluss::codem::ScalarType::Int8: {
      const auto* raw = reinterpret_cast<const std::int8_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::int8_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::UInt8: {
      const auto* raw = reinterpret_cast<const std::uint8_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint8_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::Int16: {
      const auto* raw = reinterpret_cast<const std::int16_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::int16_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::UInt16: {
      const auto* raw = reinterpret_cast<const std::uint16_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint16_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::Int32: {
      const auto* raw = reinterpret_cast<const std::int32_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::int32_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::UInt32: {
      const auto* raw = reinterpret_cast<const std::uint32_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint32_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::Int64: {
      const auto* raw = reinterpret_cast<const std::int64_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::int64_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::UInt64: {
      const auto* raw = reinterpret_cast<const std::uint64_t*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint64_t {
        return raw[static_cast<std::size_t>(row)];
      });
    }
    case pluss::codem::ScalarType::Float32: {
      const auto* raw = reinterpret_cast<const float*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint32_t {
        std::uint32_t bits = 0;
        std::memcpy(&bits, raw + static_cast<std::size_t>(row), sizeof(bits));
        return bits;
      });
    }
    case pluss::codem::ScalarType::Float64: {
      const auto* raw = reinterpret_cast<const double*>(series.raw_data());
      return group_ndistinct_tokens_(state, value, [raw](std::int64_t row) -> std::uint64_t {
        std::uint64_t bits = 0;
        std::memcpy(&bits, raw + static_cast<std::size_t>(row), sizeof(bits));
        return bits;
      });
    }
    default:
      break;
  }
  PLUSS_FAIL("group ndistinct: unsupported Series scalar type");
}

std::string group_op_token_(GroupOp op) {
  switch (op) {
    case GroupOp::Count:
      return "count";
    case GroupOp::Ndistinct:
      return "ndistinct";
    case GroupOp::Sum:
      return "sum";
    case GroupOp::Mean:
      return "mean";
    case GroupOp::Median:
      return "median";
    case GroupOp::Min:
      return "min";
    case GroupOp::Max:
      return "max";
    case GroupOp::Std:
      return "std";
    case GroupOp::Var:
      return "var";
    case GroupOp::Mode:
      return "mode";
    default:
      return "group";
  }
}

std::string group_value_output_name_(std::string_view value_name, GroupOp op) {
  const auto op_name = group_op_token_(op);
  if (value_name.empty()) {
    return op_name;
  }
  return pluss::tils::OutputEngine::format("{}_{}", value_name, op_name);
}

GroupFactorization_ factor_group_keys_(std::span<const Shelf> keys,
                                       std::int64_t nrows,
                                       const ShelfGroupOptions& options,
                                       std::string_view where) {
  PLUSS_CHECK(!keys.empty(), std::string(where) + ": expected at least one key");

  GroupFactorization_ factor;
  factor.included.assign(static_cast<std::size_t>(nrows), true);
  factor.group_ids.assign(static_cast<std::size_t>(nrows), -1);

  bool masked_out = false;
  for (const auto& key : keys) {
    PLUSS_CHECK(key.defined(), std::string(where) + ": key shelf is undefined");
    PLUSS_CHECK(key.size() == nrows, std::string(where) + ": key length mismatch");
    if (!options.dropnull || !detail::has_mask(key)) {
      continue;
    }
    masked_out = true;
    const auto valid = detail::validity_mask(key)->host<bool>();
    std::transform(
        factor.included.begin(),
        factor.included.end(),
        valid.begin(),
        factor.included.begin(),
        std::logical_and<bool>{});
  }
  factor.all_included = !masked_out || std::all_of(
      factor.included.begin(),
      factor.included.end(),
      [](bool value) { return value; });

  // Integer-like keys without missing cells are compared as bytes; any other key goes through the general row comparison.
  std::vector<pluss::Series> key_data;
  std::vector<std::pair<const std::byte*, std::size_t>> raw_keys;
  bool bytes_equal_is_key_equal = true;
  for (const auto& key : keys) {
    // A missing key cell is only skipped (never grouped) when missing keys are dropped, and then the row is left out already.
    // A missing key cell of a single key is kept as a group of its own below (with one key, no other key cell has to match it).
    bool plain = key.kind() == ShelfKind::Series && (!detail::has_mask(key) || options.dropnull || keys.size() == 1) && key.as_series().dim() == 1;
    if (plain) {
      switch (key.as_series().scalar_type()) {
        case pluss::codem::ScalarType::Bool:
        case pluss::codem::ScalarType::Int8:
        case pluss::codem::ScalarType::UInt8:
        case pluss::codem::ScalarType::Int16:
        case pluss::codem::ScalarType::UInt16:
        case pluss::codem::ScalarType::Int32:
        case pluss::codem::ScalarType::UInt32:
        case pluss::codem::ScalarType::Int64:
        case pluss::codem::ScalarType::UInt64:
          break;
        default:
          plain = false;
      }
    }
    if (!plain) {
      bytes_equal_is_key_equal = false;
      break;
    }
    key_data.push_back(key.as_series().contiguous());
    raw_keys.emplace_back(reinterpret_cast<const std::byte*>(key_data.back().raw_data()), key_data.back().dtype().itemsize);
  }
  const auto same_key = [&](std::int64_t row, std::int64_t first_row) {
    if (bytes_equal_is_key_equal) {
      for (const auto& [data, width] : raw_keys) {
        if (std::memcmp(data + static_cast<std::ptrdiff_t>(row) * static_cast<std::ptrdiff_t>(width),
                        data + static_cast<std::ptrdiff_t>(first_row) * static_cast<std::ptrdiff_t>(width), width) != 0) {
          return false;
        }
      }
      return true;
    }
    return group_compare_key_rows_(keys, row, first_row) == 0;
  };

  // One integer-like key (the usual case): the value itself is the table key, so there is no hash pass, no second array of
  // hashes, and no look-up of the first row of a group to compare with.
  std::vector<std::size_t> row_hashes;
  bool grouped_by_text = false;
  const bool single_plain_key = bytes_equal_is_key_equal && raw_keys.size() == 1;
  // One key with missing cells that are kept: the rows with a key are grouped as above, then the missing cells join one group put
  // where their first row falls among the groups.
  const bool keep_null_key = single_plain_key && !options.dropnull && detail::has_mask(keys.front());
  std::vector<bool> key_valid;
  if (keep_null_key) {
    key_valid = detail::validity_mask(keys.front())->host<bool>();
    for (std::size_t row = 0; row < key_valid.size(); ++row) factor.included[row] = key_valid[row];
    masked_out = true;
  }
  if (single_plain_key) {
    const auto [data, width] = raw_keys.front();
    using KeyTable_ = detail::KeyTable;
    // What one run of rows found: the key and the first row of each group, in the order the groups first appear in it.
    struct Piece_ {
      std::vector<std::uint64_t> keys;
      std::vector<std::int64_t> first_rows;
    };
    // The rows are read at the key's own width, so a key is one load.
    const auto group_rows = [&]<class Raw>(const Raw* keys_raw) {
      auto* ids = factor.group_ids.data();
      const auto fill_piece = [&](std::int64_t begin, std::int64_t end, Piece_& piece) {
        KeyTable_ table;
        for (std::int64_t row = begin; row < end; ++row) {
          if (masked_out && !factor.included[static_cast<std::size_t>(row)]) {
            continue;
          }
          const std::uint64_t key = keys_raw[row];
          bool added = false;
          ids[row] = table.find_or_add(key, added);
          if (added) {
            piece.keys.push_back(key);
            piece.first_rows.push_back(row);
          }
        }
      };
      // Many distinct keys in a first run of rows means the groups are many and cutting the rows would cost the merge of
      // as many groups per piece: then one piece. Otherwise the rows are cut by the rule of pluss::mic::row_pieces.
      std::int64_t pieces = 1;
      if (pluss::mic::row_pieces(nrows, 1) > 1) {
        Piece_ sample;
        fill_piece(0, std::min(nrows, pluss::mic::kFanOutMinPieceCells), sample);
        const auto distinct = static_cast<std::int64_t>(sample.keys.size());
        if (distinct * 2 <= std::min(nrows, pluss::mic::kFanOutMinPieceCells)) {
          pieces = pluss::mic::row_pieces(nrows, distinct);
        }
      }
      const auto rows_per_piece = (nrows + pieces - 1) / pieces;
      std::vector<Piece_> parts(static_cast<std::size_t>(pieces));
      const auto run = [&](std::int64_t piece) {
        fill_piece(piece * rows_per_piece, std::min(nrows, (piece + 1) * rows_per_piece), parts[static_cast<std::size_t>(piece)]);
      };
      if (pieces == 1) {
        run(0);
        factor.first_rows = std::move(parts.front().first_rows);
        return;
      }
      pluss::tils::parfor(pieces, run);
      // The pieces meet in row order, so a group gets the id of its first appearance in the whole run.
      KeyTable_ whole;
      std::vector<std::vector<std::int64_t>> to_whole(parts.size());
      for (std::size_t p = 0; p < parts.size(); ++p) {
        to_whole[p].resize(parts[p].keys.size());
        for (std::size_t g = 0; g < parts[p].keys.size(); ++g) {
          bool added = false;
          to_whole[p][g] = whole.find_or_add(parts[p].keys[g], added);
          if (added) factor.first_rows.push_back(parts[p].first_rows[g]);
        }
      }
      pluss::tils::parfor(pieces, [&](std::int64_t piece) {
        const auto& map = to_whole[static_cast<std::size_t>(piece)];
        const auto end = std::min(nrows, (piece + 1) * rows_per_piece);
        for (std::int64_t row = piece * rows_per_piece; row < end; ++row) {
          if (ids[row] >= 0) ids[row] = map[static_cast<std::size_t>(ids[row])];
        }
      });
    };
    switch (width) {
      case 1: group_rows(reinterpret_cast<const std::uint8_t*>(data)); break;
      case 2: group_rows(reinterpret_cast<const std::uint16_t*>(data)); break;
      case 4: group_rows(reinterpret_cast<const std::uint32_t*>(data)); break;
      default: group_rows(reinterpret_cast<const std::uint64_t*>(data)); break;
    }
    if (keep_null_key) {
      std::int64_t null_row = -1;
      for (std::int64_t row = 0; row < nrows; ++row) {
        if (!key_valid[static_cast<std::size_t>(row)]) {
          null_row = row;
          break;
        }
      }
      factor.included.assign(static_cast<std::size_t>(nrows), true);
      masked_out = false;
      if (null_row >= 0) {
        // Groups are numbered in the order of their first rows, so the group of the missing cells goes in before the first one that starts later.
        const auto at = static_cast<std::int64_t>(std::lower_bound(factor.first_rows.begin(), factor.first_rows.end(), null_row) - factor.first_rows.begin());
        factor.first_rows.insert(factor.first_rows.begin() + at, null_row);
        auto* ids = factor.group_ids.data();
        pluss::mic::for_row_pieces(nrows, pluss::mic::row_pieces(nrows, 1), [&](std::int64_t begin, std::int64_t end) {
          for (std::int64_t row = begin; row < end; ++row) {
            ids[row] = ids[row] < 0 ? at : (ids[row] >= at ? ids[row] + 1 : ids[row]);
          }
        });
      }
      factor.all_included = true;
    }
    // The rows kept and their groups, from the group of every row (-1 for a row left out).
    if (!masked_out) {
      factor.included_rows.resize(static_cast<std::size_t>(nrows));
      factor.included_group_ids.resize(static_cast<std::size_t>(nrows));
      pluss::mic::for_row_pieces(nrows, pluss::mic::row_pieces(nrows, 1), [&](std::int64_t begin, std::int64_t end) {
        std::iota(factor.included_rows.begin() + begin, factor.included_rows.begin() + end, begin);
        std::copy(factor.group_ids.begin() + begin, factor.group_ids.begin() + end, factor.included_group_ids.begin() + begin);
      });
    } else {
      for (std::int64_t row = 0; row < nrows; ++row) {
        if (factor.included[static_cast<std::size_t>(row)]) {
          factor.included_rows.push_back(row);
          factor.included_group_ids.push_back(factor.group_ids[static_cast<std::size_t>(row)]);
        }
      }
    }
  } else {
    // Text keys with no missing cell: the rows are put in groups by the text itself, the groups numbered as they first appear.
    bool text_keys = !keys.empty() && factor.all_included;
    for (const auto& key : keys) {
      text_keys = text_keys && key.kind() == ShelfKind::Note && !detail::has_mask(key);
    }
    if (text_keys) {
      if (auto cells = detail::row_groups_of(std::vector<Shelf>(keys.begin(), keys.end()), nrows)) {
        factor.group_ids = std::move(cells->code);
        factor.first_rows = std::move(cells->first_rows);
        factor.included_rows.resize(static_cast<std::size_t>(nrows));
        std::iota(factor.included_rows.begin(), factor.included_rows.end(), std::int64_t{0});
        factor.included_group_ids = factor.group_ids;
        grouped_by_text = true;
      }
    }
    if (!grouped_by_text) {
      row_hashes = prepare_group_row_hashes_(keys, nrows);
    }
  }

  // Open addressing over (hash, group id): one flat table, no per-group allocation. The hashes are spread by a multiplicative
  // step first, since hashes of numbers can share their low bits.
  struct Slot_ {
    std::size_t hash{0};
    std::int64_t group{-1};
  };
  std::size_t table_bits = 10;
  std::vector<Slot_> table(std::size_t{1} << table_bits);
  const auto place = [](std::size_t hash, std::size_t bits) {
    return static_cast<std::size_t>((static_cast<std::uint64_t>(hash) * 0x9E3779B97F4A7C15ULL) >> (64U - bits));
  };
  const auto grow = [&]() {
    ++table_bits;
    std::vector<Slot_> bigger(std::size_t{1} << table_bits);
    const auto mask = bigger.size() - 1;
    for (const auto& slot : table) {
      if (slot.group < 0) continue;
      auto pos = place(slot.hash, table_bits);
      while (bigger[pos].group >= 0) pos = (pos + 1) & mask;
      bigger[pos] = slot;
    }
    table.swap(bigger);
  };
  if (!single_plain_key && !grouped_by_text) {
  factor.included_rows.reserve(static_cast<std::size_t>(nrows));
  factor.included_group_ids.reserve(static_cast<std::size_t>(nrows));
  for (std::int64_t row = 0; row < nrows; ++row) {
    if (!factor.included[static_cast<std::size_t>(row)]) {
      continue;
    }
    factor.included_rows.push_back(row);

    const auto hash = row_hashes[static_cast<std::size_t>(row)];
    const auto mask = table.size() - 1;
    auto pos = place(hash, table_bits);
    std::int64_t group_id = -1;
    while (table[pos].group >= 0) {
      if (table[pos].hash == hash && same_key(row, factor.first_rows[static_cast<std::size_t>(table[pos].group)])) {
        group_id = table[pos].group;
        break;
      }
      pos = (pos + 1) & mask;
    }

    if (group_id < 0) {
      group_id = static_cast<std::int64_t>(factor.first_rows.size());
      factor.first_rows.push_back(row);
      table[pos] = Slot_{hash, group_id};
      if (factor.first_rows.size() * 2 > table.size()) {
        grow();
      }
    }
    factor.group_ids[static_cast<std::size_t>(row)] = group_id;
    factor.included_group_ids.push_back(group_id);
  }
  }

  factor.ngroups = static_cast<std::int64_t>(factor.first_rows.size());
  factor.order.resize(static_cast<std::size_t>(factor.ngroups));
  std::iota(factor.order.begin(), factor.order.end(), 0);

  if (options.sort && factor.ngroups > 1) {
    std::stable_sort(
        factor.order.begin(),
        factor.order.end(),
        [&](std::int64_t lhs_group, std::int64_t rhs_group) {
          const auto lhs_row = factor.first_rows[static_cast<std::size_t>(lhs_group)];
          const auto rhs_row = factor.first_rows[static_cast<std::size_t>(rhs_group)];
          return group_compare_key_rows_(keys, lhs_row, rhs_row) < 0;
        });
  }

  factor.order_positions.assign(static_cast<std::size_t>(factor.ngroups), 0);
  factor.ordered_first_rows.resize(static_cast<std::size_t>(factor.ngroups));
  for (std::size_t sorted_pos = 0; sorted_pos < factor.order.size(); ++sorted_pos) {
    const auto group_id = factor.order[sorted_pos];
    factor.order_positions[static_cast<std::size_t>(group_id)] =
        static_cast<std::int64_t>(sorted_pos);
    factor.ordered_first_rows[sorted_pos] =
        factor.first_rows[static_cast<std::size_t>(group_id)];
  }

  factor.broadcast_positions.assign(static_cast<std::size_t>(nrows), 0);
  if (factor.ngroups > 0) {
    pluss::mic::for_row_pieces(nrows, pluss::mic::row_pieces(nrows, 1), [&](std::int64_t begin, std::int64_t end) {
      for (std::int64_t row = begin; row < end; ++row) {
        const auto group_id = factor.group_ids[static_cast<std::size_t>(row)];
        if (!factor.included[static_cast<std::size_t>(row)] || group_id < 0) {
          continue;
        }
        factor.broadcast_positions[static_cast<std::size_t>(row)] = factor.order_positions[static_cast<std::size_t>(group_id)];
      }
    });
  }

  // The rows of each group, groups in their output order and rows in their input order: a counting sort. Each piece of
  // rows counts its own groups; the pieces then take their places in every group, one after the other, so the order of the
  // rows within a group does not depend on how many pieces there were.
  const auto kept = static_cast<std::int64_t>(factor.included_rows.size());
  const auto sort_pieces = pluss::mic::row_pieces(kept, factor.ngroups);
  const auto sort_per = (kept + sort_pieces - 1) / std::max<std::int64_t>(1, sort_pieces);
  const auto groups_n = static_cast<std::size_t>(factor.ngroups);
  std::vector<std::vector<std::int64_t>> cursors(static_cast<std::size_t>(sort_pieces), std::vector<std::int64_t>(groups_n, 0));
  const auto piece_run = [&](std::int64_t piece, auto&& body) {
    const auto end = std::min(kept, (piece + 1) * sort_per);
    for (std::int64_t i = piece * sort_per; i < end; ++i) {
      body(i, static_cast<std::size_t>(factor.order_positions[static_cast<std::size_t>(factor.included_group_ids[static_cast<std::size_t>(i)])]));
    }
  };
  const auto over_pieces = [&](auto&& each_piece) {
    if (sort_pieces == 1) {
      each_piece(std::int64_t{0});
    } else {
      pluss::tils::parfor(sort_pieces, each_piece);
    }
  };
  over_pieces([&](std::int64_t piece) {
    auto& counts = cursors[static_cast<std::size_t>(piece)];
    piece_run(piece, [&](std::int64_t, std::size_t pos) { ++counts[pos]; });
  });
  factor.group_offsets.assign(groups_n + 1, 0);
  for (std::size_t pos = 0; pos < groups_n; ++pos) {
    std::int64_t at = factor.group_offsets[pos];
    for (auto& counts : cursors) {
      const auto here = counts[pos];
      counts[pos] = at;  // from now the place where this piece starts in this group
      at += here;
    }
    factor.group_offsets[pos + 1] = at;
  }
  factor.grouped_rows.resize(factor.included_rows.size());
  over_pieces([&](std::int64_t piece) {
    auto& next = cursors[static_cast<std::size_t>(piece)];
    piece_run(piece, [&](std::int64_t i, std::size_t pos) {
      factor.grouped_rows[static_cast<std::size_t>(next[pos]++)] = factor.included_rows[static_cast<std::size_t>(i)];
    });
  });

  return factor;
}

GroupState_ build_group_state_(std::span<const Shelf> keys,
                               std::span<const std::string> names,
                               std::int64_t nrows,
                               const ShelfGroupOptions& options,
                               std::string_view where) {
  PLUSS_CHECK(keys.size() == names.size(), std::string(where) + ": key/name size mismatch");

  auto factor = factor_group_keys_(keys, nrows, options, where);

  GroupState_ state;
  state.keys.assign(keys.begin(), keys.end());
  state.names.assign(names.begin(), names.end());
  state.included = std::move(factor.included);
  state.all_included = factor.all_included;
  state.included_rows = std::move(factor.included_rows);
  state.group_ids = std::move(factor.group_ids);
  state.included_group_ids = std::move(factor.included_group_ids);
  state.first_rows = std::move(factor.first_rows);
  state.ngroups = factor.ngroups;
  state.order = std::move(factor.order);
  state.order_positions = std::move(factor.order_positions);
  state.ordered_first_rows = std::move(factor.ordered_first_rows);
  state.broadcast_positions = std::move(factor.broadcast_positions);
  state.group_offsets = std::move(factor.group_offsets);
  state.grouped_rows = std::move(factor.grouped_rows);

  state.included_mask_cpu = group_bool_mask_(state.included);
  state.included_rows_cpu = group_i64_series_(state.included_rows);
  state.group_ids_cpu = group_i64_series_(state.group_ids);
  state.included_group_ids_cpu = group_i64_series_(state.included_group_ids);

  return state;
}

Shelf reorder_group_shelf_(const Shelf& value, const GroupState_& state) {
  if (state.order.empty()) {
    return value;
  }
  return value.take(state.order);
}

std::vector<std::pair<std::string, Shelf>> group_key_columns_(const GroupState_& state) {
  std::vector<std::pair<std::string, Shelf>> out;
  out.reserve(state.keys.size());
  for (std::size_t i = 0; i < state.keys.size(); ++i) {
    out.emplace_back(state.names[i], state.keys[i].take(state.ordered_first_rows));
  }
  return out;
}

Shelf group_empty_transform_shelf_(const Shelf& value,
                                     GroupOp op,
                                     std::int64_t size) {
  switch (op) {
    case GroupOp::Count:
    case GroupOp::Ndistinct:
      return detail::with_mask(
          group_i64_shelf_(std::vector<std::int64_t>(static_cast<std::size_t>(size), 0)),
          group_bool_mask_(std::vector<bool>(static_cast<std::size_t>(size), false)));
    case GroupOp::Mode:
      if (value.kind() == ShelfKind::Note) {
        return group_note_shelf_(
            std::vector<std::string>(static_cast<std::size_t>(size)),
            std::vector<bool>(static_cast<std::size_t>(size), false));
      }
      [[fallthrough]];
    case GroupOp::Sum:
    case GroupOp::Mean:
    case GroupOp::Median:
    case GroupOp::Min:
    case GroupOp::Max:
    case GroupOp::Std:
    case GroupOp::Var:
      return group_f64_shelf_(
          std::vector<double>(static_cast<std::size_t>(size), 0.0),
          std::vector<bool>(static_cast<std::size_t>(size), false));
  }
  PLUSS_FAIL("group: unsupported transform op");
}

Shelf group_broadcast_shelf_(const Shelf& grouped, const GroupState_& state) {
  PLUSS_CHECK(grouped.size() == state.ngroups,
              "group: grouped transform result length mismatch");

  if (state.group_ids.empty()) {
    return grouped.take(std::span<const std::int64_t>{});
  }
  if (state.ngroups == 0) {
    return detail::with_mask(
        grouped.take(std::span<const std::int64_t>{}),
        group_bool_mask_(std::vector<bool>(state.group_ids.size(), false)));
  }

  // Every row has a group: the value of each row is taken straight by the group of its row.
  // (take carries the validity of each group along with its value, so a group with a missing value gives a missing row.)
  if (state.included_rows.size() == state.group_ids.size()) {
    return grouped.take(std::span<const std::int64_t>(state.broadcast_positions.data(), state.broadcast_positions.size()));
  }

  std::vector<std::int64_t> indices = state.broadcast_positions;
  std::vector<bool> valid(state.group_ids.size(), false);
  for (const auto row : state.included_rows) {
    valid[static_cast<std::size_t>(row)] =
        detail::valid_at(grouped, indices[static_cast<std::size_t>(row)]);
  }

  auto out = grouped.take(indices);
  if (std::any_of(valid.begin(), valid.end(), [](bool value) { return !value; })) {
    auto validity = group_bool_mask_(valid, group_shelf_platform_(out));
    PLUSS_CHECK(
        validity.numel() == out.size(),
        pluss::tils::OutputEngine::format(
            "group: broadcast validity size mismatch (mask={}, out={})",
            validity.numel(),
            out.size()));
    out = detail::with_mask(out, validity);
  }
  return out;
}

pluss::Series group_keep_mask_(const Shelf& keep,
                               const GroupState_& state,
                               std::string_view where) {
  PLUSS_CHECK(keep.defined(), std::string(where) + ": keep mask is undefined");
  PLUSS_CHECK(keep.kind() == ShelfKind::Series, std::string(where) + ": keep mask must be a Bool Series shelf");
  PLUSS_CHECK(keep.as_series().scalar_type() == pluss::codem::ScalarType::Bool,
              std::string(where) + ": keep mask must be Bool");
  PLUSS_CHECK(keep.size() == state.ngroups,
              std::string(where) + ": keep mask length must equal number of groups");

  const auto platform = group_shelf_platform_(keep);
  if (state.group_ids.empty()) {
    return group_bool_mask_({}, platform);
  }
  if (state.ngroups == 0) {
    return group_bool_mask_(std::vector<bool>(state.group_ids.size(), false), platform);
  }

  auto keep_values = keep.as_series().host<bool>();
  if (detail::has_mask(keep)) {
    const auto keep_valid = detail::validity_mask(keep)->host<bool>();
    std::transform(
        keep_values.begin(),
        keep_values.end(),
        keep_valid.begin(),
        keep_values.begin(),
        std::logical_and<bool>{});
  }

  std::vector<bool> row_keep(state.group_ids.size(), false);
  for (const auto row : state.included_rows) {
    row_keep[static_cast<std::size_t>(row)] =
        keep_values[static_cast<std::size_t>(state.broadcast_positions[static_cast<std::size_t>(row)])];
  }
  return group_bool_mask_(row_keep, platform);
}

Shelf group_agg_shelf_(const GroupState_& state,
                         const Shelf* value,
                         GroupOp op,
                         std::string_view where) {
  PLUSS_CHECK(op == GroupOp::Count || value != nullptr,
              std::string(where) + ": feature is required for non-count aggregations");
  if (value == nullptr) {
    return group_count_shelf_(state);
  }

  switch (op) {
    case GroupOp::Count:
      return group_count_shelf_(state, *value);
    case GroupOp::Ndistinct:
      return group_ndistinct_shelf_(*value, state);
    case GroupOp::Mode:
      return value->kind() == ShelfKind::Note
          ? group_note_mode_shelf_(*value, state)
          : group_numeric_shelf_(*value, state, op);
    case GroupOp::Sum:
    case GroupOp::Mean:
    case GroupOp::Median:
    case GroupOp::Std:
    case GroupOp::Var:
      return group_numeric_shelf_(*value, state, op);
    case GroupOp::Min:
    case GroupOp::Max:
      if (value->kind() == ShelfKind::Timeline) {
        return group_temporal_shelf_(*value, state, op);
      }
      return group_numeric_shelf_(*value, state, op);
  }
  PLUSS_FAIL(std::string(where) + ": unsupported group aggregation op");
}

Shelf group_count_shelf_(const GroupState_& state,
                           std::optional<Shelf> value) {
  pluss::codem::Platform platform = pluss::codem::Platform::CPU;
  if (value.has_value() && value->kind() == ShelfKind::Series) {
    platform = value->as_series().platform();
  }

  if (platform == pluss::codem::Platform::CPU && !(value.has_value() && detail::has_mask(*value))) {
    return reorder_group_shelf_(Shelf(group_sizes_series_(state).to(pluss::codem::ScalarType::Int64)), state);
  }
  if (platform == pluss::codem::Platform::CPU && value.has_value() && value->kind() == ShelfKind::Series) {
    // Rows with a value, counted in place: no selection of ids first.
    const auto ids = state.group_ids_cpu.contiguous();
    const auto valid_cells = detail::validity_mask(*value)->contiguous();
    const auto* id = reinterpret_cast<const std::int64_t*>(ids.raw_data());
    const auto* ok = reinterpret_cast<const bool*>(valid_cells.raw_data());
    std::vector<std::int64_t> counts(static_cast<std::size_t>(state.ngroups), 0);
    for (std::int64_t i = 0; i < ids.numel(); ++i) {
      if (id[i] >= 0 && ok[i]) ++counts[static_cast<std::size_t>(id[i])];
    }
    return reorder_group_shelf_(group_i64_shelf_(counts), state);
  }
  pluss::Series ids = pluss::series::undefined();
  if (value.has_value() && detail::has_mask(*value)) {
    auto active = state.included_mask_cpu.platform() == platform
        ? state.included_mask_cpu
        : state.included_mask_cpu.to(platform);
    auto valid = *detail::validity_mask(*value);
    if (valid.platform() != platform) {
      valid = valid.to(platform);
    }
    active = active.logical_and(valid);
    auto all_ids = state.group_ids_cpu.platform() == platform
        ? state.group_ids_cpu
        : state.group_ids_cpu.to(platform);
    ids = all_ids.masked_select(active);
  } else if (state.all_included) {
    ids = state.group_ids_cpu.platform() == platform
        ? state.group_ids_cpu
        : state.group_ids_cpu.to(platform);
  } else {
    ids = state.included_group_ids_cpu.platform() == platform
        ? state.included_group_ids_cpu
        : state.included_group_ids_cpu.to(platform);
  }

  auto counts = pluss::series::zeros(
      {state.ngroups},
      pluss::codem::ScalarType::Float64,
      platform);
  auto ones = pluss::series::ones(
      {ids.numel()},
      pluss::codem::ScalarType::Float64,
      platform);
  counts = counts.scatter_add(0, ids, ones);
  return reorder_group_shelf_(Shelf(counts.to(pluss::codem::ScalarType::Int64)), state);
}

Shelf group_ndistinct_shelf_(const Shelf& value, const GroupState_& state) {
  switch (value.kind()) {
    case ShelfKind::Series:
      return group_ndistinct_series_shelf_(value.as_series(), state, &value);
    case ShelfKind::Timeline:
      return group_ndistinct_series_shelf_(value.as_timeline().epoch_nanos(), state, &value);
    case ShelfKind::Duration:
      return group_ndistinct_series_shelf_(
          group_i64_series_(value.as_duration().host()), state, &value);
    case ShelfKind::Note: {
      const auto note = value.as_note();
      return group_ndistinct_tokens_(state, &value, [&note](std::int64_t row) -> std::string_view {
        return note.at(row);
      });
    }
  }
  PLUSS_FAIL("group ndistinct: unsupported Shelf kind");
}

Shelf group_note_mode_shelf_(const Shelf& value, const GroupState_& state) {
  struct ModeBucket {
    std::int64_t count{0};
    std::int64_t first_row{-1};
  };

  std::vector<std::unordered_map<std::string, ModeBucket>> buckets(
      static_cast<std::size_t>(state.ngroups));
  for (std::size_t i = 0; i < state.included_rows.size(); ++i) {
    const auto row = state.included_rows[i];
    if (!detail::valid_at(value, row)) {
      continue;
    }
    const auto group_id = state.included_group_ids[i];
    auto& bucket = buckets[static_cast<std::size_t>(group_id)][shelf_key_at(value, row)];
    if (bucket.count == 0) {
      bucket.first_row = row;
    }
    ++bucket.count;
  }

  std::vector<std::string> out(static_cast<std::size_t>(state.ngroups));
  std::vector<bool> valid(static_cast<std::size_t>(state.ngroups), false);
  for (std::int64_t group = 0; group < state.ngroups; ++group) {
    std::int64_t best_count = -1;
    std::int64_t best_row = -1;
    std::string best_value;
    for (const auto& [candidate, bucket] : buckets[static_cast<std::size_t>(group)]) {
      if (bucket.count > best_count ||
          (bucket.count == best_count && (best_row < 0 || bucket.first_row < best_row))) {
        best_count = bucket.count;
        best_row = bucket.first_row;
        best_value = candidate;
      }
    }
    if (best_row >= 0) {
      out[static_cast<std::size_t>(group)] = std::move(best_value);
      valid[static_cast<std::size_t>(group)] = true;
    }
  }

  std::vector<std::string_view> views;
  views.reserve(out.size());
  for (const auto& value : out) {
    views.push_back(value);
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(views.size())};
  auto note = Shelf(pluss::coden::ops_internal::note_from_utf8(
      std::span<const std::string_view>(views.data(), views.size()),
      std::span<const std::int64_t>(shape.data(), shape.size())));
  if (std::any_of(valid.begin(), valid.end(), [](bool value) { return !value; })) {
    note = detail::with_mask(note, group_bool_mask_(valid));
  }
  return reorder_group_shelf_(note, state);
}

// Per-group set of every value tied for the highest count, sorted ascending.
// Index i of the returned vector corresponds to *original* group id i (not
// the sort-adjusted "order" position) — callers that care about output order
// must walk state.order themselves, the same way group_key_columns_ does via
// ordered_first_rows. An empty inner vector means the group had zero valid
// (non-null) observations at all.
std::vector<std::vector<std::string>> group_note_mode_ties_(const Shelf& value,
                                                             const GroupState_& state) {
  std::vector<std::unordered_map<std::string, std::int64_t>> counts(
      static_cast<std::size_t>(state.ngroups));
  for (std::size_t i = 0; i < state.included_rows.size(); ++i) {
    const auto row = state.included_rows[i];
    if (!detail::valid_at(value, row)) {
      continue;
    }
    const auto group_id = state.included_group_ids[i];
    ++counts[static_cast<std::size_t>(group_id)][shelf_key_at(value, row)];
  }

  std::vector<std::vector<std::string>> out(static_cast<std::size_t>(state.ngroups));
  for (std::int64_t group = 0; group < state.ngroups; ++group) {
    const auto& bucket = counts[static_cast<std::size_t>(group)];
    if (bucket.empty()) {
      continue;
    }
    std::int64_t best_count = 0;
    for (const auto& [candidate, count] : bucket) {
      best_count = std::max(best_count, count);
    }
    std::vector<std::string> tied;
    tied.reserve(bucket.size());
    for (const auto& [candidate, count] : bucket) {
      if (count == best_count) {
        tied.push_back(candidate);
      }
    }
    std::sort(tied.begin(), tied.end());
    out[static_cast<std::size_t>(group)] = std::move(tied);
  }
  return out;
}

// Numeric counterpart of group_note_mode_ties_: same contract, but sorted
// ascending by numeric value rather than lexicographically by string.
std::vector<std::vector<double>> group_numeric_mode_ties_(const Shelf& value,
                                                           const GroupState_& state) {
  PLUSS_CHECK(value.kind() == ShelfKind::Series && is_numeric_series_type(value.as_series()),
              "DataFrameGrouped::mode_ties: value feature must be Note or a numeric Series");
  const auto values = value.as_series().to(pluss::codem::ScalarType::Float64).host<double>();

  std::vector<std::unordered_map<double, std::int64_t>> counts(
      static_cast<std::size_t>(state.ngroups));
  for (std::size_t i = 0; i < state.included_rows.size(); ++i) {
    const auto row = state.included_rows[i];
    if (!detail::valid_at(value, row)) {
      continue;
    }
    const auto group_id = state.included_group_ids[i];
    ++counts[static_cast<std::size_t>(group_id)][values[static_cast<std::size_t>(row)]];
  }

  std::vector<std::vector<double>> out(static_cast<std::size_t>(state.ngroups));
  for (std::int64_t group = 0; group < state.ngroups; ++group) {
    const auto& bucket = counts[static_cast<std::size_t>(group)];
    if (bucket.empty()) {
      continue;
    }
    std::int64_t best_count = 0;
    for (const auto& [candidate, count] : bucket) {
      best_count = std::max(best_count, count);
    }
    std::vector<double> tied;
    tied.reserve(bucket.size());
    for (const auto& [candidate, count] : bucket) {
      if (count == best_count) {
        tied.push_back(candidate);
      }
    }
    std::sort(tied.begin(), tied.end());
    out[static_cast<std::size_t>(group)] = std::move(tied);
  }
  return out;
}

// Same idea as group_key_columns_, but each output row is one entry in
// `expanded_order_positions` (a "order" position, i.e. an index into
// state.ordered_first_rows) rather than assuming exactly one output row per
// group — the mechanism that lets a single group contribute more than one
// row to mode_ties()'s output.
std::vector<std::pair<std::string, Shelf>> group_key_columns_expanded_(
    const GroupState_& state,
    const std::vector<std::int64_t>& expanded_order_positions) {
  std::vector<std::int64_t> expanded_rows;
  expanded_rows.reserve(expanded_order_positions.size());
  for (const auto pos : expanded_order_positions) {
    expanded_rows.push_back(state.ordered_first_rows[static_cast<std::size_t>(pos)]);
  }
  std::vector<std::pair<std::string, Shelf>> out;
  out.reserve(state.keys.size());
  for (std::size_t i = 0; i < state.keys.size(); ++i) {
    out.emplace_back(state.names[i], state.keys[i].take(expanded_rows));
  }
  return out;
}

// A host reduction in one pass over the rows (two for the spread). The group of each row comes from the factorization (-1
// for a row left out by a missing key), a missing value cell is skipped in place, and no ids or values are copied out with
// a selection first. NaN stays in a sum, a mean, a minimum and a maximum, and one value gives a NaN variance (0/0), as in
// the general routines. A group with no value is missing in the result.
Shelf group_host_numeric_shelf_(const Shelf& value, const GroupState_& state, GroupOp op) {
  const auto values = value.as_series().to(pluss::codem::ScalarType::Float64).contiguous();
  const auto ids = state.group_ids_cpu.contiguous();
  const auto n = ids.numel();
  const auto* v = reinterpret_cast<const double*>(values.raw_data());
  const auto* id = reinterpret_cast<const std::int64_t*>(ids.raw_data());
  pluss::Series valid_cells = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(value)) {
    valid_cells = detail::validity_mask(value)->contiguous();
    ok = reinterpret_cast<const bool*>(valid_cells.raw_data());
  }
  const auto groups = static_cast<std::size_t>(state.ngroups);
  // The rows are cut into pieces that fill a partial result each (pluss::mic::row_pieces); one piece is the plain loop.
  const auto pieces = static_cast<std::size_t>(pluss::mic::row_pieces(n, state.ngroups));
  const auto rows_per_piece = (n + static_cast<std::int64_t>(pieces) - 1) / static_cast<std::int64_t>(pieces);
  struct Partial {
    std::vector<double> value;
    std::vector<double> count;
  };
  const auto each = [&](std::vector<Partial>& part, auto&& body) {
    const auto run = [&](std::int64_t piece) {
      auto& mine = part[static_cast<std::size_t>(piece)];
      const auto end = std::min(n, (piece + 1) * rows_per_piece);
      for (std::int64_t i = piece * rows_per_piece; i < end; ++i) {
        if (id[i] < 0 || (ok != nullptr && !ok[i])) continue;
        body(mine, static_cast<std::size_t>(id[i]), v[i]);
      }
    };
    if (pieces == 1) {
      run(0);
    } else {
      pluss::tils::parfor(static_cast<std::int64_t>(pieces), run);
    }
  };
  const auto fresh = [&] { return std::vector<Partial>(pieces, Partial{std::vector<double>(groups, 0.0), std::vector<double>(groups, 0.0)}); };
  std::vector<double> out(groups, 0.0);
  std::vector<double> count(groups, 0.0);
  const auto add_up = [&](const std::vector<Partial>& part) {
    for (const auto& p : part) {
      for (std::size_t g = 0; g < groups; ++g) {
        out[g] += p.value[g];
        count[g] += p.count[g];
      }
    }
  };
  switch (op) {
    case GroupOp::Sum: {
      auto part = fresh();
      each(part, [](Partial& p, std::size_t g, double x) { p.value[g] += x; p.count[g] += 1.0; });
      add_up(part);
      break;
    }
    case GroupOp::Min:
    case GroupOp::Max: {
      const bool want_min = op == GroupOp::Min;
      const auto better = [&](double x, double best) {
        return !std::isnan(best) && (std::isnan(x) || (want_min ? x < best : x > best));
      };
      auto part = fresh();
      each(part, [&](Partial& p, std::size_t g, double x) {
        if (p.count[g] == 0.0 || better(x, p.value[g])) p.value[g] = x;
        p.count[g] += 1.0;
      });
      for (const auto& p : part) {
        for (std::size_t g = 0; g < groups; ++g) {
          if (p.count[g] == 0.0) continue;
          if (count[g] == 0.0 || better(p.value[g], out[g])) out[g] = p.value[g];
          count[g] += p.count[g];
        }
      }
      break;
    }
    case GroupOp::Mean:
    case GroupOp::Std:
    case GroupOp::Var: {
      auto part = fresh();
      each(part, [](Partial& p, std::size_t g, double x) { p.value[g] += x; p.count[g] += 1.0; });
      add_up(part);
      for (std::size_t g = 0; g < groups; ++g) out[g] = out[g] / count[g];
      if (op != GroupOp::Mean) {
        // Squared deviations from each group's mean over (count - 1): two passes, so a large common offset does not cancel
        // the variance away.
        auto spread = fresh();
        each(spread, [&](Partial& p, std::size_t g, double x) { const double d = x - out[g]; p.value[g] += d * d; });
        for (std::size_t g = 0; g < groups; ++g) {
          double squares = 0.0;
          for (const auto& p : spread) squares += p.value[g];
          out[g] = squares / (count[g] - 1.0);
          if (op == GroupOp::Std) out[g] = std::sqrt(out[g]);
        }
      }
      break;
    }
    default:
      PLUSS_FAIL("group: no host reduction for this operation");
  }
  std::vector<bool> present(groups);
  for (std::size_t g = 0; g < groups; ++g) present[g] = count[g] > 0.0;
  return reorder_group_shelf_(Shelf(pluss::make_series(out), group_bool_mask_(present)), state);
}

Shelf group_numeric_shelf_(const Shelf& value,
                             const GroupState_& state,
                             GroupOp op) {
  PLUSS_CHECK(value.kind() == ShelfKind::Series && is_numeric_series_type(value.as_series()),
              "group: numeric aggregation requires a numeric Series shelf");
  const auto platform = value.as_series().platform();
  if (platform == pluss::codem::Platform::CPU &&
      (op == GroupOp::Sum || op == GroupOp::Mean || op == GroupOp::Min || op == GroupOp::Max ||
       op == GroupOp::Std || op == GroupOp::Var)) {
    return group_host_numeric_shelf_(value, state, op);
  }

  pluss::Series ids = pluss::series::undefined();
  pluss::Series values = pluss::series::undefined();
  auto numeric = value.as_series().to(pluss::codem::ScalarType::Float64);
  if (detail::has_mask(value)) {
    auto active = state.included_mask_cpu.platform() == platform
        ? state.included_mask_cpu
        : state.included_mask_cpu.to(platform);
    auto valid = *detail::validity_mask(value);
    if (valid.platform() != platform) {
      valid = valid.to(platform);
    }
    active = active.logical_and(valid);
    auto all_ids = state.group_ids_cpu.platform() == platform
        ? state.group_ids_cpu
        : state.group_ids_cpu.to(platform);
    ids = all_ids.masked_select(active);
    values = numeric.masked_select(active);
  } else if (state.all_included) {
    ids = state.group_ids_cpu.platform() == platform
        ? state.group_ids_cpu
        : state.group_ids_cpu.to(platform);
    values = numeric;
  } else {
    auto included_rows = state.included_rows_cpu.platform() == platform
        ? state.included_rows_cpu
        : state.included_rows_cpu.to(platform);
    ids = state.included_group_ids_cpu.platform() == platform
        ? state.included_group_ids_cpu
        : state.included_group_ids_cpu.to(platform);
    values = numeric.take(included_rows);
  }

  auto counts = pluss::series::zeros(
      {state.ngroups},
      pluss::codem::ScalarType::Float64,
      platform);
  if (platform == pluss::codem::Platform::CPU && !detail::has_mask(value)) {
    counts = group_sizes_series_(state);
  } else {
    auto ones = pluss::series::ones(
        {ids.numel()},
        pluss::codem::ScalarType::Float64,
        platform);
    counts = counts.scatter_add(0, ids, ones);
  }
  const auto any_value = counts.gt(pluss::series::zeros(
      {state.ngroups},
      pluss::codem::ScalarType::Float64,
      platform));

  pluss::Series out = pluss::series::undefined();
  pluss::Series validity = any_value;
  switch (op) {
    case GroupOp::Sum:
      out = values.grouped_sum(ids, state.ngroups);
      break;
    case GroupOp::Mean:
      out = values.grouped_mean(ids, state.ngroups);
      break;
    case GroupOp::Median:
      out = values.grouped_median(ids, state.ngroups);
      break;
    case GroupOp::Min:
      out = values.grouped_min(ids, state.ngroups);
      break;
    case GroupOp::Max:
      out = values.grouped_max(ids, state.ngroups);
      break;
    case GroupOp::Mode:
      out = values.grouped_mode(ids, state.ngroups);
      break;
    case GroupOp::Std:
    case GroupOp::Var: {
      out = op == GroupOp::Std
                ? values.grouped_std(ids, state.ngroups, 1)
                : values.grouped_var(ids, state.ngroups, 1);
      validity = counts.ge(pluss::series::ones(  // one value gives NaN (0/0), which is a value
          {state.ngroups},
          pluss::codem::ScalarType::Float64,
          platform));
      break;
    }
    case GroupOp::Count:
    case GroupOp::Ndistinct:
      PLUSS_FAIL("group: invalid numeric aggregation dispatch");
  }

  PLUSS_CHECK(
      validity.numel() == out.numel(),
      pluss::tils::OutputEngine::format(
          "group: numeric validity size mismatch (op={}, validity={}, out={})",
          group_op_token_(op),
          validity.numel(),
          out.numel()));

  return reorder_group_shelf_(Shelf(out, validity), state);
}

Shelf group_temporal_shelf_(const Shelf& value,
                              const GroupState_& state,
                              GroupOp op) {
  PLUSS_CHECK(value.kind() == ShelfKind::Timeline &&
                  (op == GroupOp::Min || op == GroupOp::Max),
              "group: temporal aggregation only supports min/max");
  const auto platform = group_shelf_platform_(value);
  const auto ticks_all = value.as_timeline().epoch_nanos();

  pluss::Series ids = pluss::series::undefined();
  pluss::Series ticks = pluss::series::undefined();
  if (detail::has_mask(value)) {
    auto active = state.included_mask_cpu.platform() == platform
        ? state.included_mask_cpu
        : state.included_mask_cpu.to(platform);
    auto valid = *detail::validity_mask(value);
    if (valid.platform() != platform) {
      valid = valid.to(platform);
    }
    active = active.logical_and(valid);
    auto all_ids = state.group_ids_cpu.platform() == platform
        ? state.group_ids_cpu
        : state.group_ids_cpu.to(platform);
    ids = all_ids.masked_select(active);
    ticks = ticks_all.masked_select(active);
  } else if (state.all_included) {
    ids = state.group_ids_cpu.platform() == platform
        ? state.group_ids_cpu
        : state.group_ids_cpu.to(platform);
    ticks = ticks_all;
  } else {
    auto included_rows = state.included_rows_cpu.platform() == platform
        ? state.included_rows_cpu
        : state.included_rows_cpu.to(platform);
    ids = state.included_group_ids_cpu.platform() == platform
        ? state.included_group_ids_cpu
        : state.included_group_ids_cpu.to(platform);
    ticks = ticks_all.take(included_rows);
  }

  auto counts = pluss::series::zeros(
      {state.ngroups},
      pluss::codem::ScalarType::Float64,
      platform);
  auto reduced = pluss::series::zeros(
      {state.ngroups},
      pluss::codem::ScalarType::Int64,
      platform);
  if (ids.numel() > 0) {
    auto ones = pluss::series::ones(
        {ids.numel()},
        pluss::codem::ScalarType::Float64,
        platform);
    counts = counts.scatter_add(0, ids, ones);
    reduced = op == GroupOp::Min
        ? ticks.grouped_min(ids, state.ngroups)
        : ticks.grouped_max(ids, state.ngroups);
  }

  const auto ordered_ticks = reorder_group_shelf_(Shelf(reduced), state);
  const auto ordered_counts = reorder_group_shelf_(Shelf(counts), state);
  const auto tick_values = ordered_ticks.as_series().host<std::int64_t>();
  const auto count_values = ordered_counts.as_series().host<double>();

  std::vector<bool> valid(count_values.size(), false);
  for (std::size_t i = 0; i < count_values.size(); ++i) {
    valid[i] = count_values[i] > 0.0;
  }

  Shelf out = Shelf(group_rebuild_timeline_like_(value.as_timeline(), tick_values));

  if (std::any_of(valid.begin(), valid.end(), [](bool flag) { return !flag; })) {
    out = detail::with_mask(out, group_bool_mask_(valid, group_shelf_platform_(out)));
  }
  return out;
}

} // namespace

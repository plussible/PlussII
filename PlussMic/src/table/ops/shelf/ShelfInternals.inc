namespace detail {

using Payload = std::variant<pluss::Series, pluss::Note, pluss::Timeline, pluss::Duration>;

class ShelfImpl final : public pluss::msharp::RefCounted {
public:
  ShelfImpl(Payload payload,
             std::optional<pluss::Series> validity_mask,
             std::optional<Shelf> display_labels,
             std::optional<std::string> display_name,
             LabelKind label_kind);

  Payload payload_;
  ShelfKind kind_{ShelfKind::Series};
  std::int64_t size_{0};
  std::string dtype_;
  std::optional<pluss::Series> validity_mask_;
  std::optional<Shelf> display_labels_;
  std::optional<std::string> display_name_;
  LabelKind label_kind_{LabelKind::Default};
};

std::vector<std::int64_t> true_positions(const pluss::Series& mask, std::int64_t expected_size, bool wanted) {
  PLUSS_CHECK(mask.defined(), "Shelf::filter: bool mask is undefined");
  PLUSS_CHECK(mask.dim() == 1, "Shelf::filter: bool mask must be 1D");
  PLUSS_CHECK(mask.numel() == expected_size, "Shelf::filter: bool mask length mismatch");
  PLUSS_CHECK(mask.scalar_type() == pluss::codem::ScalarType::Bool, "Shelf::filter: bool mask dtype must be Bool");
  std::vector<std::int64_t> out;
  if (mask.is_cpu() && mask.is_contiguous()) {  // read the flags where they are; host<bool>() would copy them first
    const auto* keep = reinterpret_cast<const bool*>(mask.raw_data());
    out.resize(static_cast<std::size_t>(std::count(keep, keep + expected_size, wanted)));
    auto* write = out.data();
    for (std::int64_t i = 0; i < expected_size; ++i) {
      if (keep[i] == wanted) {
        *write++ = i;
      }
    }
    return out;
  }
  const auto keep = mask.host<bool>();
  out.reserve(static_cast<std::size_t>(expected_size));
  for (std::int64_t i = 0; i < expected_size; ++i) {
    if (keep[static_cast<std::size_t>(i)] == wanted) {
      out.push_back(i);
    }
  }
  return out;
}

} // namespace detail

namespace {

using Payload = detail::Payload;

std::int64_t normalize_index(std::int64_t idx, std::int64_t size) {
  std::int64_t out = idx;
  if (out < 0) {
    out += size;
  }
  PLUSS_CHECK(out >= 0 && out < size, "Shelf: index out of bounds");
  return out;
}

std::pair<std::int64_t, std::int64_t> normalize_slice(std::int64_t start, std::int64_t stop, std::int64_t size) {
  std::int64_t s = start < 0 ? start + size : start;
  std::int64_t e = stop < 0 ? stop + size : stop;
  s = std::clamp<std::int64_t>(s, 0, size);
  e = std::clamp<std::int64_t>(e, 0, size);
  if (e < s) {
    e = s;
  }
  return {s, e};
}

pluss::Series bool_series_zeros(std::int64_t n) {
  PLUSS_CHECK(n >= 0, "Shelf: bool mask length must be non-negative");
  return pluss::series::zeros({n}, pluss::codem::ScalarType::Bool);
}

pluss::Series bool_series_from_u8(const std::vector<std::uint8_t>& values) {
  const auto n = static_cast<std::int64_t>(values.size());
  auto out = pluss::series::zeros({n}, pluss::codem::ScalarType::Bool);
  auto* p = reinterpret_cast<bool*>(out.raw_data());
  for (std::int64_t i = 0; i < n; ++i) {
    p[i] = values[static_cast<std::size_t>(i)] != 0;
  }
  return out;
}

// Note predicate/comparison methods return a shape-preserving Bool Note
// (pass 4 of the Note redesign) rather than a raw std::vector<uint8_t>.
pluss::Series bool_series_from_u8(const pluss::Note& mask) {
  return bool_series_from_u8(std::vector<std::uint8_t>(mask.bools().begin(), mask.bools().end()));
}

pluss::Series int64_index_series(const std::vector<std::int64_t>& values) {
  auto out = pluss::series::empty({static_cast<std::int64_t>(values.size())}, pluss::codem::ScalarType::Int64);
  if (!values.empty()) {
    std::memcpy(out.raw_data(), values.data(), values.size() * sizeof(std::int64_t));
  }
  return out;
}

Shelf default_shelf_cases_(std::int64_t size) {
  PLUSS_CHECK(size >= 0, "Shelf: default cases size must be non-negative");
  std::vector<std::int64_t> values(static_cast<std::size_t>(size));
  std::iota(values.begin(), values.end(), static_cast<std::int64_t>(0));
  return Shelf(int64_index_series(values));
}

void check_bool_mask(const pluss::Series& s, std::int64_t expected_size, std::string_view where) {
  PLUSS_CHECK(s.defined(), std::string(where) + ": bool mask is undefined");
  PLUSS_CHECK(s.dim() == 1, std::string(where) + ": bool mask must be 1D");
  PLUSS_CHECK(s.numel() == expected_size, std::string(where) + ": bool mask length mismatch");
  PLUSS_CHECK(s.scalar_type() == pluss::codem::ScalarType::Bool, std::string(where) + ": bool mask dtype must be Bool");
}

std::vector<bool> bool_vec_from_series(const pluss::Series& s, std::int64_t expected_size, std::string_view where) {
  check_bool_mask(s, expected_size, where);
  return s.host<bool>();
}

void validate_validity_mask(const std::optional<pluss::Series>& mask, std::int64_t size) {
  if (!mask.has_value()) {
    return;
  }
  const auto& m = *mask;
  PLUSS_CHECK(m.defined(), "Shelf: validity mask is undefined");
  PLUSS_CHECK(m.dim() == 1, "Shelf: validity mask must be 1D");
  PLUSS_CHECK(m.scalar_type() == pluss::codem::ScalarType::Bool, "Shelf: validity mask must use Bool dtype");
  PLUSS_CHECK(m.numel() == size, "Shelf: validity mask length mismatch");
}

void validate_display_labels(const std::optional<Shelf>& labels, std::int64_t size) {
  if (!labels.has_value()) {
    return;
  }
  const auto& shelf = *labels;
  PLUSS_CHECK(shelf.defined(), "Shelf: display labels are undefined");
  PLUSS_CHECK(shelf.size() == size, "Shelf: display labels length mismatch");
}

std::int64_t infer_size(const pluss::Series& s) {
  PLUSS_CHECK(s.defined(), "Shelf: Series payload is undefined");
  PLUSS_CHECK(s.dim() == 1, "Shelf: Series payload must be strictly 1D");
  return s.numel();
}

std::int64_t infer_size(const pluss::Note& n) {
  PLUSS_CHECK(n.defined(), "Shelf: Note payload is undefined");
  PLUSS_CHECK(n.dim() == 1, "Shelf: Note payload must be strictly 1D");
  return n.numel();
}

std::int64_t infer_size(const pluss::Timeline& t) {
  PLUSS_CHECK(t.defined(), "Shelf: Timeline payload is undefined");
  PLUSS_CHECK(t.dim() == 1, "Shelf: Timeline payload must be strictly 1D");
  return t.numel();
}

std::int64_t infer_size(const pluss::Duration& duration) {
  PLUSS_CHECK(duration.defined(), "Shelf: Duration payload is undefined");
  PLUSS_CHECK(duration.dim() == 1, "Shelf: Duration payload must be strictly 1D");
  return duration.numel();
}

ShelfKind infer_kind(const Payload& payload) {
  if (std::holds_alternative<pluss::Series>(payload)) return ShelfKind::Series;
  if (std::holds_alternative<pluss::Note>(payload)) return ShelfKind::Note;
  if (std::holds_alternative<pluss::Timeline>(payload)) return ShelfKind::Timeline;
  return ShelfKind::Duration;
}

std::int64_t infer_size(const Payload& payload) {
  return std::visit([](const auto& v) { return infer_size(v); }, payload);
}

bool is_numeric_series_type(const pluss::Series& s) {
  const auto dt = s.dtype();
  return dt.scalar == pluss::codem::ScalarType::Bool || dt.is_integral() || dt.is_floating();
}

pluss::Series shelf_non_missing_mask(const Shelf& t) {
  auto valid = detail::has_mask(t)
                   ? *detail::validity_mask(t)
                   : pluss::series::ones(
                         {t.size()}, pluss::codem::ScalarType::Bool,
                         t.kind() == ShelfKind::Series
                             ? t.as_series().platform()
                             : pluss::codem::Platform::CPU);
  if (t.kind() == ShelfKind::Timeline) {
    auto temporal_valid = t.as_timeline().isvalid();
    if (temporal_valid.platform() != valid.platform()) {
      temporal_valid = temporal_valid.to(valid.platform());
    }
    return valid.logical_and(temporal_valid);
  }
  if (t.kind() == ShelfKind::Duration) {
    auto duration_valid = t.as_duration().isvalid();
    if (duration_valid.platform() != valid.platform()) {
      duration_valid = duration_valid.to(valid.platform());
    }
    return valid.logical_and(duration_valid);
  }
  if (t.kind() != ShelfKind::Series) {
    return valid;
  }

  // Missing means the validity mask says so. A floating NaN or +-inf is a value (an invalid computation, not an absent
  // one): isnan / isinf / invalid ask about those, isnull / dropnull / fillnull never do.
  return valid;
}

// Bool Shelf: true where the cell is NaN (or +-inf), negated for notnan / notinf. A null cell and a payload that cannot hold NaN
// or infinity are never flagged.
Shelf shelf_nonfinite_mask(const Shelf& t, nonfinite::Kind kind, bool negate) {
  pluss::Series flags = pluss::series::undefined();
  if (t.kind() != ShelfKind::Series) {
    flags = pluss::series::zeros({t.size()}, pluss::codem::ScalarType::Bool);
  } else {
    std::optional<pluss::Series> present;
    if (detail::has_mask(t)) {
      present = *detail::validity_mask(t);
    }
    flags = nonfinite::flags(t.as_series(), kind, present);
  }
  if (negate) {
    flags = flags.logical_not();
  }
  Shelf out(flags);
  return detail::has_labels(t) ? detail::with_labels(out, detail::display_labels(t)) : out;
}

// The Shelf without its NaN (or +-inf) cells; null cells stay.
Shelf shelf_drop_nonfinite(const Shelf& t, nonfinite::Kind kind) {
  if (t.kind() != ShelfKind::Series || !nonfinite::can_hold(t.as_series())) {
    return t;
  }
  std::optional<pluss::Series> present;
  if (detail::has_mask(t)) {
    present = *detail::validity_mask(t);
  }
  const auto flagged = nonfinite::flags(t.as_series(), kind, present);
  const auto keep = detail::true_positions(flagged, t.size(), false);
  if (static_cast<std::int64_t>(keep.size()) == t.size()) {
    return t;
  }
  return t.take(keep);
}

// The Shelf with every NaN (or +-inf) cell replaced by `value`; null cells stay null.
Shelf shelf_fill_nonfinite(const Shelf& t, nonfinite::Kind kind, double value) {
  if (t.kind() != ShelfKind::Series || !nonfinite::can_hold(t.as_series())) {
    return t;
  }
  std::optional<pluss::Series> present;
  if (detail::has_mask(t)) {
    present = *detail::validity_mask(t);
  }
  const auto flagged = nonfinite::flags(t.as_series(), kind, present);
  const auto filled = nonfinite::fill(t.as_series(), flagged, value);
  Shelf out = present.has_value() ? Shelf(filled, *present) : Shelf(filled);
  return detail::has_labels(t) ? detail::with_labels(out, detail::display_labels(t)) : out;
}

double pearson_corr_from_vectors_(const std::vector<double>& x, const std::vector<double>& y) {
  const auto n = x.size();
  if (n < 2 || y.size() != n) {
    return std::numeric_limits<double>::quiet_NaN();
  }

  long double sum_x = 0.0L;
  long double sum_y = 0.0L;
  for (std::size_t i = 0; i < n; ++i) {
    sum_x += static_cast<long double>(x[i]);
    sum_y += static_cast<long double>(y[i]);
  }

  const long double n_ld = static_cast<long double>(n);
  const long double mean_x = sum_x / n_ld;
  const long double mean_y = sum_y / n_ld;

  long double centered_xy = 0.0L;
  long double centered_xx = 0.0L;
  long double centered_yy = 0.0L;
  for (std::size_t i = 0; i < n; ++i) {
    const long double dx = static_cast<long double>(x[i]) - mean_x;
    const long double dy = static_cast<long double>(y[i]) - mean_y;
    centered_xy += dx * dy;
    centered_xx += dx * dx;
    centered_yy += dy * dy;
  }

  if (centered_xx <= 0.0L || centered_yy <= 0.0L) {
    return std::numeric_limits<double>::quiet_NaN();
  }

  const long double denom = std::sqrt(centered_xx * centered_yy);
  if (!(denom > 0.0L)) {
    return std::numeric_limits<double>::quiet_NaN();
  }

  const double corr = static_cast<double>(centered_xy / denom);
  if (!std::isfinite(corr)) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  return std::clamp(corr, -1.0, 1.0);
}

std::vector<double> rank_average_ties_(const std::vector<double>& input, double eps = 1e-12) {
  const auto n = input.size();
  std::vector<double> out(n, 0.0);
  std::vector<std::size_t> order(n, 0);
  std::iota(order.begin(), order.end(), static_cast<std::size_t>(0));
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return input[a] < input[b];
  });

  std::size_t start = 0;
  while (start < n) {
    std::size_t stop = start + 1;
    while (stop < n && std::abs(input[order[stop]] - input[order[start]]) <= eps) {
      ++stop;
    }
    const double rank = 0.5 * (static_cast<double>(start + 1) + static_cast<double>(stop));
    for (std::size_t k = start; k < stop; ++k) {
      out[order[k]] = rank;
    }
    start = stop;
  }
  return out;
}

// Dense group of every value, values within eps of their neighbour in sorted order sharing a group (the rule rank_average_ties_ uses).
std::vector<std::int64_t> tie_groups_(const std::vector<double>& input, double eps, std::vector<std::int64_t>& sizes) {
  const auto n = input.size();
  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), static_cast<std::size_t>(0));
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return input[a] < input[b] || (input[a] == input[b] && a < b); });
  std::vector<std::int64_t> group(n, 0);
  sizes.clear();
  for (std::size_t k = 0; k < n;) {
    std::size_t stop = k + 1;
    while (stop < n && std::abs(input[order[stop]] - input[order[k]]) <= eps) ++stop;
    for (std::size_t m = k; m < stop; ++m) group[order[m]] = static_cast<std::int64_t>(sizes.size());
    sizes.push_back(static_cast<std::int64_t>(stop - k));
    k = stop;
  }
  return group;
}

// Pairs i < j with seq[i] > seq[j], by merge sort (the sequence is reordered).
std::int64_t count_inversions_(std::vector<std::int64_t>& seq) {
  const auto n = seq.size();
  std::vector<std::int64_t> buffer(n);
  std::int64_t inversions = 0;
  for (std::size_t width = 1; width < n; width *= 2) {
    for (std::size_t lo = 0; lo < n; lo += 2 * width) {
      const auto mid = std::min(lo + width, n);
      const auto hi = std::min(lo + 2 * width, n);
      std::size_t a = lo, b = mid, out = lo;
      while (a < mid && b < hi) {
        if (seq[b] < seq[a]) {
          inversions += static_cast<std::int64_t>(mid - a);
          buffer[out++] = seq[b++];
        } else {
          buffer[out++] = seq[a++];
        }
      }
      while (a < mid) buffer[out++] = seq[a++];
      while (b < hi) buffer[out++] = seq[b++];
    }
    seq.swap(buffer);
  }
  return inversions;
}

// Kendall's tau-b in n log n (Knight's method): the values are put in groups of ties, the pairs are ordered by x then y, and the
// discordant pairs are the inversions of y in that order; the concordant pairs follow from the counts of ties.
double kendall_tau_b_from_vectors_(const std::vector<double>& x, const std::vector<double>& y, double eps = 1e-12) {
  const auto n = x.size();
  if (n < 2 || y.size() != n) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  std::vector<std::int64_t> x_sizes, y_sizes;
  const auto xg = tie_groups_(x, eps, x_sizes);
  const auto yg = tie_groups_(y, eps, y_sizes);
  const auto pairs_of = [](std::int64_t t) { return t * (t - 1) / 2; };
  std::int64_t n1 = 0, n2 = 0, n3 = 0;
  for (const auto t : x_sizes) n1 += pairs_of(t);
  for (const auto t : y_sizes) n2 += pairs_of(t);
  const std::int64_t n0 = pairs_of(static_cast<std::int64_t>(n));

  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), static_cast<std::size_t>(0));
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return xg[a] != xg[b] ? xg[a] < xg[b] : yg[a] != yg[b] ? yg[a] < yg[b] : a < b;
  });
  std::vector<std::int64_t> seq(n);
  std::int64_t run = 1;
  for (std::size_t k = 0; k < n; ++k) {
    seq[k] = yg[order[k]];
    if (k > 0 && xg[order[k]] == xg[order[k - 1]] && yg[order[k]] == yg[order[k - 1]]) {
      ++run;
    } else {
      n3 += pairs_of(run);
      run = 1;
    }
  }
  n3 += pairs_of(run);
  const std::int64_t discordant = count_inversions_(seq);
  const std::int64_t concordant = n0 - n1 - n2 + n3 - discordant;

  const double den_x = static_cast<double>(n0 - n1);
  const double den_y = static_cast<double>(n0 - n2);
  if (den_x <= 0.0 || den_y <= 0.0) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  const double tau = static_cast<double>(concordant - discordant) / std::sqrt(den_x * den_y);
  if (!std::isfinite(tau)) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  return std::clamp(tau, -1.0, 1.0);
}

std::string infer_dtype(const Payload& payload) {
  return std::visit([](const auto& v) -> std::string {
    using T = std::decay_t<decltype(v)>;
    if constexpr (std::is_same_v<T, pluss::Series>) {
      return std::string(v.dtype().name);
    } else if constexpr (std::is_same_v<T, pluss::Note>) {
      return static_cast<const pluss::coden::NoteBase&>(v).is_bytes() ? "bytes" : "utf8";
    } else if constexpr (std::is_same_v<T, pluss::Timeline>) {
      return std::string("datetime64[ns, ") + std::string(v.tz()) + "]";
    } else {
      return "duration64[ns]";
    }
  }, payload);
}

pluss::msharp::intrusive_ptr<detail::ShelfImpl> build_impl(
    Payload payload,
    std::optional<pluss::Series> validity_mask,
    std::optional<Shelf> display_labels = std::nullopt,
    std::optional<std::string> display_name = std::nullopt,
    LabelKind label_kind = LabelKind::Default);

std::vector<std::int64_t> true_indices_from_mask(const pluss::Series& mask, std::int64_t expected_size) {
  return detail::true_positions(mask, expected_size);
}

std::vector<std::string> note_take_strings(const pluss::Note& note, std::span<const std::int64_t> indices, std::int64_t size) {
  std::vector<std::string> out;
  out.reserve(indices.size());
  for (const auto raw_idx : indices) {
    const auto idx = normalize_index(raw_idx, size);
    out.emplace_back(note.at(idx));
  }
  return out;
}

pluss::Timeline timeline_take(const pluss::Timeline& t, std::span<const std::int64_t> indices, std::int64_t size) {
  // The ticks are read where they are; copying the whole column to pick a few cells made a pick cost the length of the column.
  const auto& ticks = t.unsafe_ticks();
  std::vector<std::int64_t> copied;
  const std::int64_t* from = nullptr;
  if (ticks.is_cpu() && ticks.is_contiguous() && ticks.dim() == 1) {
    from = reinterpret_cast<const std::int64_t*>(ticks.raw_data());
  } else {
    copied = t.ticks();
    from = copied.data();
  }
  std::vector<std::int64_t> out;
  out.reserve(indices.size());
  for (const auto raw_idx : indices) {
    out.push_back(from[normalize_index(raw_idx, size)]);
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(out.size())};
  auto result = pluss::codeh::ops_internal::timeline_from_epoch_nanos(
      std::span<const std::int64_t>(out.data(), out.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
  result.unsafe_tz_name() = std::string(t.tz());
  return result;
}

pluss::Duration duration_take(const pluss::Duration& duration,
                              std::span<const std::int64_t> indices,
                              std::int64_t size) {
  const auto nanos = duration.host();
  std::vector<std::int64_t> out;
  out.reserve(indices.size());
  for (const auto raw_idx : indices) {
    const auto idx = normalize_index(raw_idx, size);
    out.push_back(nanos[static_cast<std::size_t>(idx)]);
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(out.size())};
  return pluss::codeh::ops_internal::duration_from_nanos(
      std::span<const std::int64_t>(out.data(), out.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
}

} // namespace

detail::ShelfImpl::ShelfImpl(Payload payload,
                               std::optional<pluss::Series> validity_mask,
                               std::optional<Shelf> display_labels,
                               std::optional<std::string> display_name,
                               LabelKind label_kind)
    : payload_(std::move(payload)),
      kind_(infer_kind(payload_)),
      size_(infer_size(payload_)),
      dtype_(infer_dtype(payload_)),
      validity_mask_(std::move(validity_mask)),
      display_labels_(std::move(display_labels)),
      display_name_(std::move(display_name)),
      label_kind_(display_labels_.has_value()
                      ? (label_kind == LabelKind::Default ? LabelKind::Custom : label_kind)
                      : LabelKind::Default) {
  // A column's values sit back to back: display and file writers read them that way. A slice such as m.select(1, 0)
  // steps over memory, so it is gathered here; data that is already contiguous is shared as it is.
  if (auto* values = std::get_if<pluss::Series>(&payload_); values != nullptr && !values->is_contiguous()) {
    *values = values->contiguous();
  }
  if (validity_mask_.has_value() && !validity_mask_->is_contiguous()) {
    validity_mask_ = validity_mask_->contiguous();
  }
  validate_validity_mask(validity_mask_, size_);
  validate_display_labels(display_labels_, size_);
}

namespace {

pluss::msharp::intrusive_ptr<detail::ShelfImpl> build_impl(
    Payload payload,
    std::optional<pluss::Series> validity_mask,
    std::optional<Shelf> display_labels,
    std::optional<std::string> display_name,
    LabelKind label_kind) {
  return pluss::msharp::make_intrusive<detail::ShelfImpl>(
      std::move(payload),
      std::move(validity_mask),
      std::move(display_labels),
      std::move(display_name),
      label_kind);
}

pluss::msharp::intrusive_ptr<detail::ShelfImpl> clone_impl(const detail::ShelfImpl& src) {
  return build_impl(src.payload_, src.validity_mask_, src.display_labels_, src.display_name_, src.label_kind_);
}

pluss::Series scalar_like_column(const pluss::Series& reference, double value) {
  // A whole-number column keeps its type for a whole-number scalar; a scalar with a fraction (or that is NaN or infinite) needs
  // Float64, or it would be cut to a whole number before it is used (a power of 0.5 on whole numbers would become a power of 0).
  const auto type = reference.scalar_type();
  const bool whole_type = reference.dtype().is_integral() || type == pluss::codem::ScalarType::Bool;
  const bool whole_value = std::isfinite(value) && value == std::floor(value);
  return pluss::series::full({reference.numel()}, value, whole_type && !whole_value ? pluss::codem::ScalarType::Float64 : type);
}

pluss::Series apply_math_series_series(
    const pluss::Series& lhs,
    const pluss::Series& rhs,
    ShelfBinaryMathOp op) {
  auto floor_divide = [](const pluss::Series& a, const pluss::Series& b) {
    auto af = a.to(pluss::codem::ScalarType::Float64);
    auto bf = b.to(pluss::codem::ScalarType::Float64);
    return af.true_divide(bf).floor();
  };
  auto safe_pow = [](const pluss::Series& a, const pluss::Series& b) {
    auto af = a.to(pluss::codem::ScalarType::Float64);
    auto bf = b.to(pluss::codem::ScalarType::Float64);
    PLUSS_CHECK(af.numel() == bf.numel(), "Shelf::pow: operand length mismatch");
    const auto av = af.host<double>();
    const auto bv = bf.host<double>();
    auto out = pluss::series::empty({af.numel()}, pluss::codem::ScalarType::Float64);
    auto* p = reinterpret_cast<double*>(out.raw_data());
    for (std::int64_t i = 0; i < af.numel(); ++i) {
      p[i] = std::pow(av[static_cast<std::size_t>(i)], bv[static_cast<std::size_t>(i)]);
    }
    return out;
  };

  switch (op) {
    case ShelfBinaryMathOp::Add:
      return lhs.add(rhs);
    case ShelfBinaryMathOp::Sub:
      return lhs.sub(rhs);
    case ShelfBinaryMathOp::Mul:
      return lhs.mul(rhs);
    case ShelfBinaryMathOp::Div:
      return lhs.div(rhs);
    case ShelfBinaryMathOp::TrueDiv:
      return lhs.true_divide(rhs);
    case ShelfBinaryMathOp::FloorDiv:
      return floor_divide(lhs, rhs);
    case ShelfBinaryMathOp::Mod:
      return lhs.remainder(rhs);
    case ShelfBinaryMathOp::Pow:
      return safe_pow(lhs, rhs);
    default:
      PLUSS_FAIL("Shelf: unsupported numeric binary op");
  }
}

pluss::Series apply_math_series_scalar(
    const pluss::Series& lhs,
    double rhs,
    ShelfBinaryMathOp op,
    bool reverse) {
  auto floor_divide_scalar = [&](double scalar, bool rev) {
    const auto s = scalar_like_column(lhs, scalar);
    return rev ? apply_math_series_series(s, lhs, ShelfBinaryMathOp::FloorDiv)
               : apply_math_series_series(lhs, s, ShelfBinaryMathOp::FloorDiv);
  };

  if (!reverse) {
    switch (op) {
      case ShelfBinaryMathOp::Add:
        return lhs.add(rhs);
      case ShelfBinaryMathOp::Sub:
        return lhs.sub(rhs);
      case ShelfBinaryMathOp::Mul:
        return lhs.mul(rhs);
      case ShelfBinaryMathOp::Div:
        return lhs.div(rhs);
      case ShelfBinaryMathOp::TrueDiv:
        return lhs.true_divide(rhs);
      case ShelfBinaryMathOp::FloorDiv:
        return floor_divide_scalar(rhs, false);
      case ShelfBinaryMathOp::Mod:
        return lhs.remainder(rhs);
      case ShelfBinaryMathOp::Pow:
        // A floating column raised to a scalar: the scalar kernel, without building a column of the scalar first.
        if (lhs.dtype().is_floating()) {
          return lhs.pow(rhs);
        }
        return apply_math_series_series(lhs, scalar_like_column(lhs, rhs), ShelfBinaryMathOp::Pow);
      default:
        PLUSS_FAIL("Shelf: unsupported numeric binary op");
    }
  }

  const auto scalar = scalar_like_column(lhs, rhs);
  if (op == ShelfBinaryMathOp::FloorDiv) {
    return floor_divide_scalar(rhs, true);
  }
  return apply_math_series_series(scalar, lhs, op);
}

pluss::Series apply_compare_series_series(
    const pluss::Series& lhs,
    const pluss::Series& rhs,
    ShelfBinaryCompareOp op) {
  switch (op) {
    case ShelfBinaryCompareOp::Eq:
      return lhs.eq(rhs);
    case ShelfBinaryCompareOp::Ne:
      return lhs.ne(rhs);
    case ShelfBinaryCompareOp::Lt:
      return lhs.lt(rhs);
    case ShelfBinaryCompareOp::Le:
      return lhs.le(rhs);
    case ShelfBinaryCompareOp::Gt:
      return lhs.gt(rhs);
    case ShelfBinaryCompareOp::Ge:
      return lhs.ge(rhs);
    default:
      PLUSS_FAIL("Shelf: unsupported compare op");
  }
}

pluss::Series apply_compare_timeline_timeline(
    const pluss::Timeline& lhs,
    const pluss::Timeline& rhs,
    ShelfBinaryCompareOp op) {
  switch (op) {
    case ShelfBinaryCompareOp::Eq:
      return lhs.eq(rhs);
    case ShelfBinaryCompareOp::Ne:
      return lhs.ne(rhs);
    case ShelfBinaryCompareOp::Lt:
      return lhs.lt(rhs);
    case ShelfBinaryCompareOp::Le:
      return lhs.le(rhs);
    case ShelfBinaryCompareOp::Gt:
      return lhs.gt(rhs);
    case ShelfBinaryCompareOp::Ge:
      return lhs.ge(rhs);
    default:
      PLUSS_FAIL("Shelf: unsupported temporal compare op");
  }
}

pluss::Series apply_compare_series_scalar(
    const pluss::Series& lhs,
    double rhs,
    ShelfBinaryCompareOp op) {
  switch (op) {
    case ShelfBinaryCompareOp::Eq:
      return lhs.eq(rhs);
    case ShelfBinaryCompareOp::Ne:
      return lhs.ne(rhs);
    case ShelfBinaryCompareOp::Lt:
      return lhs.lt(rhs);
    case ShelfBinaryCompareOp::Le:
      return lhs.le(rhs);
    case ShelfBinaryCompareOp::Gt:
      return lhs.gt(rhs);
    case ShelfBinaryCompareOp::Ge:
      return lhs.ge(rhs);
    default:
      PLUSS_FAIL("Shelf: unsupported compare op");
  }
}

std::optional<pluss::Series> combine_validity_masks(const Shelf& lhs, const Shelf& rhs) {
  if (detail::has_mask(lhs) && detail::has_mask(rhs)) {
    return detail::validity_mask(lhs)->logical_and(*detail::validity_mask(rhs));
  }
  if (detail::has_mask(lhs)) {
    return detail::validity_mask(lhs);
  }
  if (detail::has_mask(rhs)) {
    return detail::validity_mask(rhs);
  }
  return std::nullopt;
}

std::optional<pluss::Series> broadcast_validity_mask_to_size(
    const std::optional<pluss::Series>& mask,
    std::int64_t output_size,
    std::string_view where) {
  if (!mask.has_value()) {
    return std::nullopt;
  }

  PLUSS_CHECK(mask->dim() == 1, std::string(where) + ": validity mask must be 1D");
  PLUSS_CHECK(mask->scalar_type() == pluss::codem::ScalarType::Bool,
              std::string(where) + ": validity mask must use Bool dtype");

  if (mask->numel() == output_size) {
    return mask;
  }

  PLUSS_CHECK(mask->numel() == 1,
              std::string(where) + ": validity mask must match output size or be scalar-like");

  const bool valid = bool_vec_from_series(*mask, 1, where)[0];
  if (valid) {
    return std::nullopt;
  }
  return pluss::series::zeros({output_size}, pluss::codem::ScalarType::Bool);
}

std::optional<pluss::Series> combine_validity_masks_broadcast(
    const Shelf& lhs,
    const Shelf& rhs,
    std::int64_t output_size) {
  auto lhs_mask = broadcast_validity_mask_to_size(detail::validity_mask(lhs), output_size, "Shelf::compare");
  auto rhs_mask = broadcast_validity_mask_to_size(detail::validity_mask(rhs), output_size, "Shelf::compare");
  if (lhs_mask.has_value() && rhs_mask.has_value()) {
    return lhs_mask->logical_and(*rhs_mask);
  }
  if (lhs_mask.has_value()) {
    return lhs_mask;
  }
  if (rhs_mask.has_value()) {
    return rhs_mask;
  }
  return std::nullopt;
}

bool parse_double_exact(std::string_view text, double& out) {
  std::string owned(text);
  char* end = nullptr;
  out = std::strtod(owned.c_str(), &end);
  return end != nullptr && *end == '\0' && std::isfinite(out);
}

bool parse_bool_like(std::string_view text, bool& out) {
  std::string low(text);
  std::transform(low.begin(), low.end(), low.begin(), [](char ch) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  });
  if (low == "true" || low == "1" || low == "yes") {
    out = true;
    return true;
  }
  if (low == "false" || low == "0" || low == "no") {
    out = false;
    return true;
  }
  return false;
}

bool extract_numeric_value(const pluss::Series& s, std::int64_t idx, double& out) {
  const auto* base = s.raw_data();
  switch (s.scalar_type()) {
    case pluss::codem::ScalarType::Bool:
      out = reinterpret_cast<const bool*>(base)[idx] ? 1.0 : 0.0;
      return true;
    case pluss::codem::ScalarType::Int8:
      out = static_cast<double>(reinterpret_cast<const std::int8_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::Int16:
      out = static_cast<double>(reinterpret_cast<const std::int16_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::Int32:
      out = static_cast<double>(reinterpret_cast<const std::int32_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::Int64:
      out = static_cast<double>(reinterpret_cast<const std::int64_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::UInt8:
      out = static_cast<double>(reinterpret_cast<const std::uint8_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::UInt16:
      out = static_cast<double>(reinterpret_cast<const std::uint16_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::UInt32:
      out = static_cast<double>(reinterpret_cast<const std::uint32_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::UInt64:
      out = static_cast<double>(reinterpret_cast<const std::uint64_t*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::Float16:
      out = pluss::codem::float16_to_float(reinterpret_cast<const pluss::codem::Float16*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::BFloat16:
      out = pluss::codem::bfloat16_to_float(reinterpret_cast<const pluss::codem::BFloat16*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::Float32:
      out = static_cast<double>(reinterpret_cast<const float*>(base)[idx]);
      return true;
    case pluss::codem::ScalarType::Float64:
      out = reinterpret_cast<const double*>(base)[idx];
      return true;
    default:
      return false;
  }
}

std::string shelf_scalar_string_at(const Shelf& t, std::int64_t row) {
  auto format_float = [](double value, int precision) {
    // "%.*g" writes the same text as a default-float stream of that precision, without building a stream for every cell.
    char buffer[40];
    const int length = std::snprintf(buffer, sizeof(buffer), "%.*g", precision, value);
    return std::string(buffer, static_cast<std::size_t>(length));
  };
  auto series_scalar_string_at = [&](const pluss::Series& s, std::int64_t idx) -> std::string {
    const auto* base = s.raw_data();
    switch (s.scalar_type()) {
      case pluss::codem::ScalarType::Bool:
        return reinterpret_cast<const bool*>(base)[idx] ? "true" : "false";
      case pluss::codem::ScalarType::Int8:
        return std::to_string(static_cast<int>(reinterpret_cast<const std::int8_t*>(base)[idx]));
      case pluss::codem::ScalarType::Int16:
        return std::to_string(reinterpret_cast<const std::int16_t*>(base)[idx]);
      case pluss::codem::ScalarType::Int32:
        return std::to_string(reinterpret_cast<const std::int32_t*>(base)[idx]);
      case pluss::codem::ScalarType::Int64:
        return std::to_string(reinterpret_cast<const std::int64_t*>(base)[idx]);
      case pluss::codem::ScalarType::UInt8:
        return std::to_string(static_cast<unsigned>(reinterpret_cast<const std::uint8_t*>(base)[idx]));
      case pluss::codem::ScalarType::UInt16:
        return std::to_string(reinterpret_cast<const std::uint16_t*>(base)[idx]);
      case pluss::codem::ScalarType::UInt32:
        return std::to_string(reinterpret_cast<const std::uint32_t*>(base)[idx]);
      case pluss::codem::ScalarType::UInt64:
        return std::to_string(reinterpret_cast<const std::uint64_t*>(base)[idx]);
      case pluss::codem::ScalarType::Float16:
        return format_float(pluss::codem::float16_to_float(reinterpret_cast<const pluss::codem::Float16*>(base)[idx]), 6);
      case pluss::codem::ScalarType::BFloat16:
        return format_float(pluss::codem::bfloat16_to_float(reinterpret_cast<const pluss::codem::BFloat16*>(base)[idx]), 6);
      case pluss::codem::ScalarType::Float32:
        return format_float(static_cast<double>(reinterpret_cast<const float*>(base)[idx]), 8);
      case pluss::codem::ScalarType::Float64:
        return format_float(reinterpret_cast<const double*>(base)[idx], 12);
      default:
        return "";
    }
  };

  switch (t.kind()) {
    case ShelfKind::Series:
      return series_scalar_string_at(t.as_series(), row);
    case ShelfKind::Note:
      return std::string(t.as_note().at(row));
    case ShelfKind::Timeline: {
      // Read the one tick in place: ticks() copies the whole column, which made a scan over a timeline column quadratic.
      const auto& ticks = t.as_timeline().unsafe_ticks();
      if (ticks.is_contiguous()) return std::to_string(reinterpret_cast<const std::int64_t*>(ticks.raw_data())[row]);
      return std::to_string(t.as_timeline().ticks()[static_cast<std::size_t>(row)]);
    }
    case ShelfKind::Duration:
      return std::to_string(t.as_duration().host()[static_cast<std::size_t>(row)]);
  }
  PLUSS_FAIL("Shelf: unsupported payload kind in scalar formatting");
}

// Identity key of one cell: like shelf_scalar_string_at, except that a floating-point value is written with the shortest text that reads back
// as the same double, so two different doubles never share a key (shelf_scalar_string_at keeps 12 digits, which is right for display).
std::string shelf_key_at(const Shelf& t, std::int64_t row) {
  if (t.kind() == ShelfKind::Series) {
    const auto& series = t.as_series();
    const auto* base = series.raw_data();
    double value = 0.0;
    bool floating = true;
    switch (series.scalar_type()) {
      case pluss::codem::ScalarType::Float64:
        value = reinterpret_cast<const double*>(base)[row];
        break;
      case pluss::codem::ScalarType::Float32:
        value = static_cast<double>(reinterpret_cast<const float*>(base)[row]);
        break;
      default:
        floating = false;
        break;
    }
    if (floating) {
      if (std::isnan(value)) {
        return "NaN";
      }
      if (value == 0.0) {
        value = 0.0;
      }
      char buffer[40];
      const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
      return std::string(buffer, result.ptr);
    }
  }
  return shelf_scalar_string_at(t, row);
}

// Equal means the same value: two floating-point cells are equal when they are the same number (NaN equals NaN, and zero equals
// negative zero).
std::optional<detail::CellGroups> cell_groups(const Shelf& t) {
  const auto n = t.size();
  detail::CellGroups out;
  out.code.assign(static_cast<std::size_t>(n), -1);
  pluss::Series valid_cells = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(t)) {
    valid_cells = detail::validity_mask(t)->contiguous();
    ok = reinterpret_cast<const bool*>(valid_cells.raw_data());
  }
  out.first_rows.reserve(1024);
  // key_at(row): the 64-bit identity of an observed cell; for text, text_at(row): the cell as a string.
  const auto run = [&](auto&& id_of) {
    for (std::int64_t row = 0; row < n; ++row) {
      if (ok != nullptr && !ok[row]) {
        if (out.null_group < 0) {
          out.null_group = static_cast<std::int64_t>(out.first_rows.size());
          out.first_rows.push_back(row);
        }
        out.code[static_cast<std::size_t>(row)] = out.null_group;
        continue;
      }
      out.code[static_cast<std::size_t>(row)] = id_of(row);
    }
  };
  const auto numeric = [&](auto&& key_at) {
    detail::KeyTable table;
    std::vector<std::int64_t> group_of;  // the group id of each id of the table
    run([&](std::int64_t row) {
      bool added = false;
      const auto local = table.find_or_add(key_at(row), added);
      if (added) {
        group_of.push_back(static_cast<std::int64_t>(out.first_rows.size()));
        out.first_rows.push_back(row);
      }
      return group_of[static_cast<std::size_t>(local)];
    });
  };
  // Integer cells whose values lie in a range not much wider than the number of rows: the group of a value is looked up in an array indexed by the value,
  // which reads memory in step with the values instead of at random places in a hash table. Group ids come in the order the values first appear, as with
  // the hash table. Returns false (nothing done) when the range is too wide.
  const auto dense = [&](auto&& value_at) -> bool {
    std::int64_t lo = std::numeric_limits<std::int64_t>::max();
    std::int64_t hi = std::numeric_limits<std::int64_t>::min();
    for (std::int64_t row = 0; row < n; ++row) {
      if (ok != nullptr && !ok[row]) continue;
      const std::int64_t v = value_at(row);
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
    if (lo > hi) return false;
    const auto width = static_cast<__int128>(hi) - static_cast<__int128>(lo);
    if (width > static_cast<__int128>(4) * n + 4096) return false;
    std::vector<std::int32_t> group_at(static_cast<std::size_t>(width) + 1, -1);
    run([&](std::int64_t row) {
      auto& slot = group_at[static_cast<std::size_t>(value_at(row) - lo)];
      if (slot < 0) {
        slot = static_cast<std::int32_t>(out.first_rows.size());
        out.first_rows.push_back(row);
      }
      return static_cast<std::int64_t>(slot);
    });
    return true;
  };
  const auto float_key = [](double v) -> std::uint64_t {
    if (std::isnan(v)) return 0x7ff8000000000000ULL;
    if (v == 0.0) return 0;
    std::uint64_t bits;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
  };
  switch (t.kind()) {
    case ShelfKind::Series: {
      const auto series = t.as_series().contiguous();
      const auto* base = series.raw_data();
      using ST = pluss::codem::ScalarType;
      switch (series.scalar_type()) {
        case ST::Bool: numeric([&](std::int64_t r) { return std::uint64_t{reinterpret_cast<const bool*>(base)[r]}; }); break;
        case ST::Int8: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::int8_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(reinterpret_cast<const std::int8_t*>(base)[r])); }); break;
        case ST::Int16: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::int16_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(reinterpret_cast<const std::int16_t*>(base)[r])); }); break;
        case ST::Int32: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::int32_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(reinterpret_cast<const std::int32_t*>(base)[r])); }); break;
        case ST::Int64: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::int64_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return static_cast<std::uint64_t>(reinterpret_cast<const std::int64_t*>(base)[r]); }); break;
        case ST::UInt8: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::uint8_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return std::uint64_t{reinterpret_cast<const std::uint8_t*>(base)[r]}; }); break;
        case ST::UInt16: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::uint16_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return std::uint64_t{reinterpret_cast<const std::uint16_t*>(base)[r]}; }); break;
        case ST::UInt32: if (dense([&](std::int64_t r) { return static_cast<std::int64_t>(reinterpret_cast<const std::uint32_t*>(base)[r]); })) break; numeric([&](std::int64_t r) { return std::uint64_t{reinterpret_cast<const std::uint32_t*>(base)[r]}; }); break;
        case ST::UInt64: numeric([&](std::int64_t r) { return reinterpret_cast<const std::uint64_t*>(base)[r]; }); break;
        case ST::Float32: numeric([&](std::int64_t r) { return float_key(static_cast<double>(reinterpret_cast<const float*>(base)[r])); }); break;
        case ST::Float64: numeric([&](std::int64_t r) { return float_key(reinterpret_cast<const double*>(base)[r]); }); break;
        default: return std::nullopt;
      }
      return out;
    }
    case ShelfKind::Timeline: {
      const auto& ticks = t.as_timeline().unsafe_ticks();
      if (!ticks.is_contiguous()) return std::nullopt;
      const auto* base = reinterpret_cast<const std::int64_t*>(ticks.raw_data());
      numeric([&](std::int64_t r) { return static_cast<std::uint64_t>(base[r]); });
      return out;
    }
    case ShelfKind::Note: {
      const auto& note = t.as_note();
      std::unordered_map<std::string_view, std::int64_t> seen;
      seen.reserve(static_cast<std::size_t>(std::min<std::int64_t>(n, 1 << 16)));
      run([&](std::int64_t row) {
        const auto cell = note.at(row);
        const auto [it, added] = seen.emplace(cell, static_cast<std::int64_t>(out.first_rows.size()));
        if (added) out.first_rows.push_back(row);
        return it->second;
      });
      return out;
    }
    default:
      return std::nullopt;
  }
}

bool compare_numbers(double lhs, double rhs, ShelfBinaryCompareOp op) {
  switch (op) {
    case ShelfBinaryCompareOp::Eq:
      return lhs == rhs;
    case ShelfBinaryCompareOp::Ne:
      return lhs != rhs;
    case ShelfBinaryCompareOp::Lt:
      return lhs < rhs;
    case ShelfBinaryCompareOp::Le:
      return lhs <= rhs;
    case ShelfBinaryCompareOp::Gt:
      return lhs > rhs;
    case ShelfBinaryCompareOp::Ge:
      return lhs >= rhs;
    default:
      return false;
  }
}

pluss::Series bool_series_from_bools(const std::vector<bool>& values) {
  auto out = pluss::series::zeros({static_cast<std::int64_t>(values.size())}, pluss::codem::ScalarType::Bool);
  auto* p = reinterpret_cast<bool*>(out.raw_data());
  for (std::size_t i = 0; i < values.size(); ++i) {
    p[i] = values[i];
  }
  return out;
}

bool all_true(const std::vector<bool>& values) {
  return std::all_of(values.begin(), values.end(), [](bool v) { return v; });
}

void copy_series_value(
    const pluss::Series& src,
    std::int64_t src_idx,
    pluss::Series& dst,
    std::int64_t dst_idx) {
  PLUSS_CHECK(src.scalar_type() == dst.scalar_type(), "Shelf: dtype mismatch in copy_series_value");
  switch (src.scalar_type()) {
    case pluss::codem::ScalarType::Bool:
      reinterpret_cast<bool*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const bool*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Int8:
      reinterpret_cast<std::int8_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::int8_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Int16:
      reinterpret_cast<std::int16_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::int16_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Int32:
      reinterpret_cast<std::int32_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::int32_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Int64:
      reinterpret_cast<std::int64_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::int64_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::UInt8:
      reinterpret_cast<std::uint8_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::uint8_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::UInt16:
      reinterpret_cast<std::uint16_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::uint16_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::UInt32:
      reinterpret_cast<std::uint32_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::uint32_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::UInt64:
      reinterpret_cast<std::uint64_t*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const std::uint64_t*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Float16:
      reinterpret_cast<pluss::codem::Float16*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const pluss::codem::Float16*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::BFloat16:
      reinterpret_cast<pluss::codem::BFloat16*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const pluss::codem::BFloat16*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Float32:
      reinterpret_cast<float*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const float*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Float64:
      reinterpret_cast<double*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const double*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Complex64:
      reinterpret_cast<pluss::codem::Complex64*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const pluss::codem::Complex64*>(src.raw_data())[src_idx];
      return;
    case pluss::codem::ScalarType::Complex128:
      reinterpret_cast<pluss::codem::Complex128*>(dst.raw_data())[dst_idx] =
          reinterpret_cast<const pluss::codem::Complex128*>(src.raw_data())[src_idx];
      return;
    default:
      PLUSS_FAIL("Shelf: unsupported Series dtype in copy_series_value");
  }
}

pluss::Note rebuild_note_like(const pluss::Note& reference, const std::vector<std::string>& values) {
  std::vector<std::string_view> views;
  views.reserve(values.size());
  for (const auto& v : values) {
    views.emplace_back(v);
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(views.size())};
  if (static_cast<const pluss::coden::NoteBase&>(reference).is_bytes()) {
    return pluss::coden::ops_internal::note_from_bytes(
        std::span<const std::string_view>(views.data(), views.size()),
        std::span<const std::int64_t>(shape.data(), shape.size()));
  }
  return pluss::coden::ops_internal::note_from_utf8(
      std::span<const std::string_view>(views.data(), views.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
}

pluss::Timeline rebuild_timeline_like(const pluss::Timeline& reference, const std::vector<std::int64_t>& ticks) {
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(ticks.size())};
  auto out = pluss::codeh::ops_internal::timeline_from_epoch_nanos(
      std::span<const std::int64_t>(ticks.data(), ticks.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
  out.unsafe_tz_name() = std::string(reference.tz());
  return out;
}

pluss::Note make_utf8_note_packed(std::vector<char>&& arena, std::vector<std::pair<std::size_t, std::size_t>>&& spans) {
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(spans.size())};
  return pluss::coden::ops_internal::note_from_utf8_packed(
      std::move(arena), std::move(spans), std::span<const std::int64_t>(shape.data(), shape.size()));
}

pluss::Note make_utf8_note(const std::vector<std::string>& values) {
  std::size_t bytes = 0;
  for (const auto& v : values) bytes += v.size();
  std::vector<char> arena;
  arena.reserve(bytes);
  std::vector<std::pair<std::size_t, std::size_t>> spans;
  spans.reserve(values.size());
  for (const auto& v : values) {
    spans.emplace_back(arena.size(), v.size());
    arena.insert(arena.end(), v.begin(), v.end());
  }
  return make_utf8_note_packed(std::move(arena), std::move(spans));
}

std::optional<pluss::Series> optional_mask_from_valid(const std::vector<bool>& valid) {
  if (all_true(valid)) {
    return std::nullopt;
  }
  return bool_series_from_bools(valid);
}

std::optional<pluss::Series> merge_masks(
    const std::optional<pluss::Series>& lhs,
    const std::optional<pluss::Series>& rhs) {
  if (lhs.has_value() && rhs.has_value()) {
    return lhs->logical_and(*rhs);
  }
  if (lhs.has_value()) {
    return lhs;
  }
  if (rhs.has_value()) {
    return rhs;
  }
  return std::nullopt;
}

// Forward or backward fill of a contiguous CPU Series, by moving the bytes of a cell where they are: the flags are read in place, a run of missing
// cells takes the nearest observed cell before (or after) it, at most `limit` cells deep (all of them when limit is -1).
// Nothing for a Series that is not on the CPU or not contiguous.
std::optional<Shelf> fill_series_in_place(const Shelf& t, const pluss::Series& non_missing, std::int64_t limit, bool forward) {
  const auto series = t.as_series();
  if (!series.is_cpu() || !series.is_contiguous() || series.dim() != 1 || !non_missing.is_cpu() || !non_missing.is_contiguous()) {
    return std::nullopt;
  }
  const auto n = series.numel();
  const auto width = static_cast<std::size_t>(series.dtype().itemsize);
  const auto* flags = reinterpret_cast<const bool*>(non_missing.raw_data());
  auto out = series.clone();
  auto* data = reinterpret_cast<std::byte*>(out.raw_data());
  auto valid = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
  auto* now = reinterpret_cast<bool*>(valid.raw_data());
  std::memcpy(now, flags, static_cast<std::size_t>(n));
  bool all_valid = true;
  std::int64_t run = 0;       // cells filled in the current stretch of missing cells
  std::int64_t source = -1;   // the observed cell the stretch takes from
  for (std::int64_t k = 0; k < n; ++k) {
    const auto i = forward ? k : n - 1 - k;
    if (flags[i]) {
      source = i;
      run = 0;
      continue;
    }
    if (source >= 0 && (limit < 0 || run < limit)) {
      std::memcpy(data + static_cast<std::size_t>(i) * width, data + static_cast<std::size_t>(source) * width, width);
      now[i] = true;
      ++run;
    } else {
      all_valid = false;
    }
  }
  if (all_valid) {
    return Shelf(out);
  }
  return Shelf(out, valid);
}

Shelf forward_fill_shelf(const Shelf& t, std::int64_t limit = -1) {
  PLUSS_CHECK(limit == -1 || limit >= 0, "Shelf::ffill: limit must be -1 or >= 0");
  const auto non_missing = shelf_non_missing_mask(t);
  if (!detail::has_mask(t) && non_missing.all().item<bool>()) {
    return t;
  }
  if (limit == 0) {
    return t;
  }
  if (t.kind() == ShelfKind::Series) {
    if (auto fast = fill_series_in_place(t, non_missing.contiguous(), limit, true)) {
      return *fast;
    }
  }
  auto valid = non_missing.host<bool>();
  if (valid.empty()) {
    return t;
  }

  switch (t.kind()) {
    case ShelfKind::Series: {
      auto out = t.as_series().clone();
      std::int64_t filled_run = 0;
      for (std::int64_t i = 1; i < t.size(); ++i) {
        if (valid[static_cast<std::size_t>(i)]) {
          filled_run = 0;
          continue;
        }
        if (valid[static_cast<std::size_t>(i - 1)] &&
            (limit < 0 || filled_run < limit)) {
          copy_series_value(out, i - 1, out, i);
          valid[static_cast<std::size_t>(i)] = true;
          ++filled_run;
        }
      }
      if (all_true(valid)) {
        return Shelf(out);
      }
      return Shelf(out, bool_series_from_bools(valid));
    }
    case ShelfKind::Note: {
      std::vector<std::string> values;
      values.reserve(static_cast<std::size_t>(t.size()));
      for (std::int64_t i = 0; i < t.size(); ++i) {
        values.emplace_back(t.as_note().at(i));
      }
      std::int64_t filled_run = 0;
      for (std::int64_t i = 1; i < t.size(); ++i) {
        if (valid[static_cast<std::size_t>(i)]) {
          filled_run = 0;
          continue;
        }
        if (valid[static_cast<std::size_t>(i - 1)] &&
            (limit < 0 || filled_run < limit)) {
          values[static_cast<std::size_t>(i)] = values[static_cast<std::size_t>(i - 1)];
          valid[static_cast<std::size_t>(i)] = true;
          ++filled_run;
        }
      }
      auto out = rebuild_note_like(t.as_note(), values);
      if (all_true(valid)) {
        return Shelf(out);
      }
      return Shelf(out, bool_series_from_bools(valid));
    }
    case ShelfKind::Timeline: {
      auto ticks = t.as_timeline().ticks();
      std::int64_t filled_run = 0;
      for (std::int64_t i = 1; i < t.size(); ++i) {
        if (valid[static_cast<std::size_t>(i)]) {
          filled_run = 0;
          continue;
        }
        if (valid[static_cast<std::size_t>(i - 1)] &&
            (limit < 0 || filled_run < limit)) {
          ticks[static_cast<std::size_t>(i)] = ticks[static_cast<std::size_t>(i - 1)];
          valid[static_cast<std::size_t>(i)] = true;
          ++filled_run;
        }
      }
      auto out = rebuild_timeline_like(t.as_timeline(), ticks);
      if (all_true(valid)) {
        return Shelf(out);
      }
      return Shelf(out, bool_series_from_bools(valid));
    }
    default:
      return t;
  }
}

Shelf backward_fill_shelf(const Shelf& t, std::int64_t limit = -1) {
  PLUSS_CHECK(limit == -1 || limit >= 0, "Shelf::bfill: limit must be -1 or >= 0");
  const auto non_missing = shelf_non_missing_mask(t);
  if (!detail::has_mask(t) && non_missing.all().item<bool>()) {
    return t;
  }
  if (limit == 0) {
    return t;
  }
  if (t.kind() == ShelfKind::Series) {
    if (auto fast = fill_series_in_place(t, non_missing.contiguous(), limit, false)) {
      return *fast;
    }
  }
  auto valid = non_missing.host<bool>();
  if (valid.empty()) {
    return t;
  }

  switch (t.kind()) {
    case ShelfKind::Series: {
      auto out = t.as_series().clone();
      std::int64_t filled_run = 0;
      for (std::int64_t i = t.size() - 2; i >= 0; --i) {
        if (valid[static_cast<std::size_t>(i)]) {
          filled_run = 0;
          continue;
        }
        if (valid[static_cast<std::size_t>(i + 1)] &&
            (limit < 0 || filled_run < limit)) {
          copy_series_value(out, i + 1, out, i);
          valid[static_cast<std::size_t>(i)] = true;
          ++filled_run;
        }
      }
      if (all_true(valid)) {
        return Shelf(out);
      }
      return Shelf(out, bool_series_from_bools(valid));
    }
    case ShelfKind::Note: {
      std::vector<std::string> values;
      values.reserve(static_cast<std::size_t>(t.size()));
      for (std::int64_t i = 0; i < t.size(); ++i) {
        values.emplace_back(t.as_note().at(i));
      }
      std::int64_t filled_run = 0;
      for (std::int64_t i = t.size() - 2; i >= 0; --i) {
        if (valid[static_cast<std::size_t>(i)]) {
          filled_run = 0;
          continue;
        }
        if (valid[static_cast<std::size_t>(i + 1)] &&
            (limit < 0 || filled_run < limit)) {
          values[static_cast<std::size_t>(i)] = values[static_cast<std::size_t>(i + 1)];
          valid[static_cast<std::size_t>(i)] = true;
          ++filled_run;
        }
      }
      auto out = rebuild_note_like(t.as_note(), values);
      if (all_true(valid)) {
        return Shelf(out);
      }
      return Shelf(out, bool_series_from_bools(valid));
    }
    case ShelfKind::Timeline: {
      auto ticks = t.as_timeline().ticks();
      std::int64_t filled_run = 0;
      for (std::int64_t i = t.size() - 2; i >= 0; --i) {
        if (valid[static_cast<std::size_t>(i)]) {
          filled_run = 0;
          continue;
        }
        if (valid[static_cast<std::size_t>(i + 1)] &&
            (limit < 0 || filled_run < limit)) {
          ticks[static_cast<std::size_t>(i)] = ticks[static_cast<std::size_t>(i + 1)];
          valid[static_cast<std::size_t>(i)] = true;
          ++filled_run;
        }
      }
      auto out = rebuild_timeline_like(t.as_timeline(), ticks);
      if (all_true(valid)) {
        return Shelf(out);
      }
      return Shelf(out, bool_series_from_bools(valid));
    }
    default:
      return t;
  }
}

} // namespace

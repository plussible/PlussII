Shelf::Shelf(pluss::msharp::intrusive_ptr<detail::ShelfImpl> impl) : impl_(std::move(impl)) {}

Shelf::Shelf() = default;

namespace {

std::optional<Shelf> range_display_labels_from_options_(std::int64_t size,
                                                         const ShelfOptions& options) {
  if (!options.rangelbl) {
    return std::nullopt;
  }
  return default_shelf_cases_(size);
}

pluss::msharp::intrusive_ptr<detail::ShelfImpl> build_shelf_impl_with_options_(
    Payload payload,
    std::optional<pluss::Series> validity_mask,
    const ShelfOptions& options) {
  const auto size = std::visit([](const auto& value) { return infer_size(value); }, payload);
  return build_impl(std::move(payload),
                    std::move(validity_mask),
                    range_display_labels_from_options_(size, options),
                    std::nullopt,
                    options.rangelbl ? LabelKind::Case : LabelKind::Default);
}

} // namespace

Shelf::Shelf(const pluss::Series& data, std::optional<pluss::Series> validity_mask)
    : impl_(build_impl(Payload{data}, std::move(validity_mask))) {}

Shelf::Shelf(const pluss::Series& data, const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::nullopt, options)) {}

Shelf::Shelf(const pluss::Series& data,
               std::optional<pluss::Series> validity_mask,
               const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::move(validity_mask), options)) {}

Shelf::Shelf(const pluss::Note& data, std::optional<pluss::Series> validity_mask)
    : impl_(build_impl(Payload{data}, std::move(validity_mask))) {}

Shelf::Shelf(const pluss::Note& data, const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::nullopt, options)) {}

Shelf::Shelf(const pluss::Note& data,
               std::optional<pluss::Series> validity_mask,
               const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::move(validity_mask), options)) {}

Shelf::Shelf(const pluss::Timeline& data, std::optional<pluss::Series> validity_mask)
    : impl_(build_impl(Payload{data}, std::move(validity_mask))) {}

Shelf::Shelf(const pluss::Timeline& data, const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::nullopt, options)) {}

Shelf::Shelf(const pluss::Timeline& data,
               std::optional<pluss::Series> validity_mask,
               const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::move(validity_mask), options)) {}

Shelf::Shelf(const pluss::Duration& data, std::optional<pluss::Series> validity_mask)
    : impl_(build_impl(Payload{data}, std::move(validity_mask))) {}

Shelf::Shelf(const pluss::Duration& data, const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::nullopt, options)) {}

Shelf::Shelf(const pluss::Duration& data,
               std::optional<pluss::Series> validity_mask,
               const ShelfOptions& options)
    : impl_(build_shelf_impl_with_options_(Payload{data}, std::move(validity_mask), options)) {}

Shelf::Shelf(const Shelf& other) = default;
Shelf::Shelf(Shelf&& other) noexcept = default;
Shelf& Shelf::operator=(const Shelf& other) = default;
Shelf& Shelf::operator=(Shelf&& other) noexcept = default;
Shelf::~Shelf() = default;

bool Shelf::defined() const noexcept { return static_cast<bool>(impl_); }
bool Shelf::unique() const noexcept { return impl_.unique(); }
bool Shelf::same_payload_(const Shelf& other) const noexcept {
  return impl_.get() == other.impl_.get();
}

const detail::ShelfImpl& Shelf::impl_ref_() const {
  PLUSS_CHECK(defined(), "Shelf: undefined handle");
  return *impl_;
}

detail::ShelfImpl& Shelf::mut_impl_() {
  PLUSS_CHECK(defined(), "Shelf: undefined handle");
  if (!impl_.unique()) {
    impl_ = clone_impl(*impl_);
  }
  return *impl_;
}

namespace detail {

LabelKind label_kind(const Shelf& shelf) {
  return shelf.impl_ref_().label_kind_;
}

Shelf with_label_kind(const Shelf& shelf, LabelKind kind) {
  auto out = shelf;
  return with_label_kind_(out, kind);
}

Shelf& with_label_kind_(Shelf& shelf, LabelKind kind) {
  shelf.mut_impl_().label_kind_ = kind;
  return shelf;
}

} // namespace detail

std::int64_t Shelf::size() const { return impl_ref_().size_; }
std::int64_t Shelf::ncases() const { return size(); }
std::pair<std::int64_t, std::int64_t> Shelf::shape() const {
  return {size(), 1};
}
ShelfKind Shelf::kind() const { return impl_ref_().kind_; }
std::string Shelf::ptype() const {
  switch (kind()) {
    case ShelfKind::Series:
      return "Series";
    case ShelfKind::Note:
      return "Note";
    case ShelfKind::Timeline:
      return "Timeline";
    case ShelfKind::Duration:
      return "Duration";
  }
  return "Unknown";
}
std::string Shelf::dtype() const { return impl_ref_().dtype_; }
ShelfValue Shelf::value() const { return ShelfValue(*this); }

pluss::kindle::Stream Shelf::kindelize() const {
  return pluss::kindle::Stream::from_shelf(*this);
}

pluss::scribble::Slot Shelf::scribbelize() const {
  return pluss::scribble::Slot::from_shelf(*this);
}
bool Shelf::is_valid(std::int64_t row) const {
  const auto idx = normalize_index(row, size());
  if (!has_mask()) {
    return true;
  }
  const auto& mask = *validity_mask();
  if (mask.platform() == pluss::codem::Platform::CPU &&
      mask.scalar_type() == pluss::codem::ScalarType::Bool &&
      mask.is_contiguous()) {
    return reinterpret_cast<const bool*>(mask.raw_data())[static_cast<std::size_t>(idx)];
  }
  return mask.host<bool>().array().data.at(static_cast<std::size_t>(idx));
}

bool Shelf::has_mask() const { return impl_ref_().validity_mask_.has_value(); }

const std::optional<pluss::Series>& Shelf::validity_mask() const {
  return impl_ref_().validity_mask_;
}

bool Shelf::has_labels() const {
  return impl_ref_().display_labels_.has_value();
}

Shelf Shelf::display_labels() const {
  const auto& src = impl_ref_();
  PLUSS_CHECK(src.display_labels_.has_value(), "Shelf::display_labels: labels are not set");
  return *src.display_labels_;
}

Shelf Shelf::with_labels(const Shelf& labels) const {
  PLUSS_CHECK(labels.defined(), "Shelf::with_labels: labels are undefined");
  PLUSS_CHECK(labels.size() == size(), "Shelf::with_labels: labels length mismatch");
  auto clean_labels = labels.label().reset();

  const auto& src = impl_ref_();
  return Shelf(build_impl(src.payload_,
                           src.validity_mask_,
                           std::move(clean_labels),
                           src.display_name_,
                           LabelKind::Custom));
}

Shelf& Shelf::with_labels_(const Shelf& labels) {
  PLUSS_CHECK(labels.defined(), "Shelf::with_labels_: labels are undefined");
  PLUSS_CHECK(labels.size() == size(), "Shelf::with_labels_: labels length mismatch");

  auto& w = mut_impl_();
  w.display_labels_ = labels.label().reset();
  w.label_kind_ = LabelKind::Custom;
  return *this;
}

Shelf Shelf::clear_labels() const {
  const auto& src = impl_ref_();
  return Shelf(build_impl(src.payload_, src.validity_mask_, std::nullopt, src.display_name_));
}

Shelf& Shelf::clear_labels_() {
  mut_impl_().display_labels_.reset();
  mut_impl_().label_kind_ = LabelKind::Default;
  return *this;
}

bool Shelf::has_caselbl() const {
  return has_labels();
}

Shelf Shelf::caselbl() const {
  if (has_labels()) {
    return display_labels();
  }
  return default_shelf_cases_(size());
}

Shelf Shelf::caselbl(const Shelf& labels) const {
  return with_labels(labels);
}

Shelf& Shelf::caselbl_(const Shelf& labels) {
  return with_labels_(labels);
}

Shelf Shelf::rangelbl() const {
  auto out = with_labels(default_shelf_cases_(size()));
  return detail::with_label_kind(out, LabelKind::Case);
}

Shelf& Shelf::rangelbl_() {
  with_labels_(default_shelf_cases_(size()));
  detail::with_label_kind_(*this, LabelKind::Case);
  return *this;
}

Shelf Shelf::clear_caselbl() const {
  return clear_labels();
}

Shelf& Shelf::clear_caselbl_() {
  return clear_labels_();
}

ShelfLabelAccessor Shelf::label() const {
  return ShelfLabelAccessor(*this);
}

ShelfLabelAccessor::ShelfLabelAccessor(Shelf base)
    : base_(std::move(base)) {}

Shelf ShelfLabelAccessor::values() const {
  return base_.caselbl();
}

bool ShelfLabelAccessor::has() const {
  return base_.has_caselbl();
}

Shelf ShelfLabelAccessor::set(const Shelf& labels) const {
  return base_.caselbl(labels);
}

Shelf ShelfLabelAccessor::range() const {
  return base_.rangelbl();
}

Shelf ShelfLabelAccessor::reset() const {
  return base_.clear_caselbl();
}

Shelf ShelfLabelAccessor::align(const Shelf& target_labels, const AlignOptions& options) const {
  return base_.align(target_labels, options);
}

namespace {

std::string label_key_at_(const Shelf& labels, std::int64_t row) {
  return detail::valid_at(labels, row) ? shelf_scalar_string_at(labels, row) : std::string{"<NULL>"};
}

Shelf make_position_shelf_(const std::vector<std::int64_t>& positions, const Shelf* labels = nullptr) {
  auto out = Shelf(pluss::make_series(positions));
  if (labels != nullptr && labels->defined() && labels->size() == out.size()) {
    out = out.label().set(*labels);
  }
  return out;
}

Shelf make_label_note_shelf_(const std::vector<std::string>& values, std::string_view display_name) {
  return Shelf(pluss::make_note(values)).label().reset().name(std::string(display_name));
}

struct LabelSetOperands_ {
  Shelf left{};
  Shelf right{};
  bool dtype_preserving{false};
};

bool same_payload_platform_(const Shelf& left, const Shelf& right) {
  return shelf_payload_platform_(left) == shelf_payload_platform_(right);
}

Shelf series_label_as_(const Shelf& value,
                        pluss::codem::ScalarType dtype,
                        pluss::codem::Platform platform) {
  auto series = value.as_series();
  if (series.scalar_type() != dtype) {
    series = series.to(dtype);
  }
  if (series.platform() != platform) {
    series = series.to(platform);
  }
  return Shelf(series, detail::validity_mask(value)).label().reset();
}

Shelf timeline_payload_(const Shelf& value) {
  if (value.kind() == ShelfKind::Timeline) {
    return value;
  }
  PLUSS_FAIL("Shelf::label: expected temporal payload");
}

LabelSetOperands_ label_set_operands_(const Shelf& left, const Shelf& right) {
  if (left.kind() == right.kind()) {
    if (left.kind() == ShelfKind::Series) {
      const auto platform = left.as_series().platform();
      if (left.as_series().scalar_type() == right.as_series().scalar_type()) {
        const auto dtype = left.as_series().scalar_type();
        return {series_label_as_(left, dtype, platform), series_label_as_(right, dtype, platform), true};
      }
      if (is_numeric_series_type(left.as_series()) && is_numeric_series_type(right.as_series())) {
        return {
            series_label_as_(left, pluss::codem::ScalarType::Float64, platform),
            series_label_as_(right, pluss::codem::ScalarType::Float64, platform),
            true};
      }
      return {left, right, false};
    }
    if (!same_payload_platform_(left, right)) {
      return {left, right, false};
    }
    return {left.label().reset(), right.label().reset(), true};
  }

  const auto left_temporal = left.kind() == ShelfKind::Timeline;
  const auto right_temporal = right.kind() == ShelfKind::Timeline;
  if (left_temporal && right_temporal && same_payload_platform_(timeline_payload_(left), timeline_payload_(right))) {
    return {timeline_payload_(left).label().reset(), timeline_payload_(right).label().reset(), true};
  }

  if (left.kind() == ShelfKind::Series && right.kind() == ShelfKind::Series &&
      is_numeric_series_type(left.as_series()) && is_numeric_series_type(right.as_series())) {
    const auto platform = left.as_series().platform();
    return {
        series_label_as_(left, pluss::codem::ScalarType::Float64, platform),
        series_label_as_(right, pluss::codem::ScalarType::Float64, platform),
        true};
  }

  return {left, right, false};
}

Shelf label_take_reset_(const Shelf& labels, const std::vector<std::int64_t>& indices) {
  return labels.take(std::span<const std::int64_t>(indices.data(), indices.size())).label().reset();
}

Shelf label_concat_reset_(const Shelf& left,
                           const std::vector<std::int64_t>& left_indices,
                           const Shelf& right,
                           const std::vector<std::int64_t>& right_indices,
                           std::string_view display_name) {
  auto left_part = label_take_reset_(left, left_indices);
  auto right_part = label_take_reset_(right, right_indices);
  if (left_part.size() == 0) {
    return right_part.name(std::string(display_name));
  }
  if (right_part.size() == 0) {
    return left_part.name(std::string(display_name));
  }
  return left_part.append(right_part).label().reset().name(std::string(display_name));
}

bool label_is_complex_(const pluss::Series& series) {
  return series.scalar_type() == pluss::codem::ScalarType::Complex64 || series.scalar_type() == pluss::codem::ScalarType::Complex128;
}

// Ids for the cells of two label columns of one type with no missing cells: equal cells (of either column) get one id.
struct LabelIds_ {
  std::vector<std::int64_t> left;
  std::vector<std::int64_t> right;
  std::int64_t groups{0};
};

std::optional<LabelIds_> label_cell_ids_(const Shelf& left, const Shelf& right) {
  LabelIds_ out;
  if (left.kind() == ShelfKind::Series && right.kind() == ShelfKind::Series &&
      left.as_series().scalar_type() == right.as_series().scalar_type()) {
    std::vector<std::uint64_t> lw, rw;
    if (!detail::key_words(left, lw) || !detail::key_words(right, rw)) {
      return std::nullopt;
    }
    detail::KeyTable table(lw.size() + rw.size());
    bool added = false;
    out.left.resize(lw.size());
    out.right.resize(rw.size());
    for (std::size_t i = 0; i < lw.size(); ++i) out.left[i] = table.find_or_add(lw[i], added);
    for (std::size_t i = 0; i < rw.size(); ++i) out.right[i] = table.find_or_add(rw[i], added);
    out.groups = static_cast<std::int64_t>(table.size());
    return out;
  }
  if (left.kind() == ShelfKind::Note && right.kind() == ShelfKind::Note && !detail::has_mask(left) && !detail::has_mask(right)) {
    std::unordered_map<std::string_view, std::int64_t> ids;
    ids.reserve(static_cast<std::size_t>(left.size() + right.size()));
    const auto& ln = left.as_note();
    const auto& rn = right.as_note();
    out.left.resize(static_cast<std::size_t>(left.size()));
    out.right.resize(static_cast<std::size_t>(right.size()));
    for (std::int64_t i = 0; i < left.size(); ++i) out.left[static_cast<std::size_t>(i)] = ids.emplace(ln.at(i), static_cast<std::int64_t>(ids.size())).first->second;
    for (std::int64_t i = 0; i < right.size(); ++i) out.right[static_cast<std::size_t>(i)] = ids.emplace(rn.at(i), static_cast<std::int64_t>(ids.size())).first->second;
    out.groups = static_cast<std::int64_t>(ids.size());
    return out;
  }
  return std::nullopt;
}

std::unordered_set<std::string> label_key_set_(const Shelf& labels) {
  std::unordered_set<std::string> out;
  out.reserve(static_cast<std::size_t>(labels.size()));
  for (std::int64_t row = 0; row < labels.size(); ++row) {
    out.insert(label_key_at_(labels, row));
  }
  return out;
}

std::unordered_map<std::string, std::vector<std::int64_t>> label_positions_by_key_(const Shelf& labels) {
  std::unordered_map<std::string, std::vector<std::int64_t>> out;
  out.reserve(static_cast<std::size_t>(labels.size()));
  for (std::int64_t row = 0; row < labels.size(); ++row) {
    out[label_key_at_(labels, row)].push_back(row);
  }
  return out;
}

} // namespace

Shelf ShelfLabelAccessor::unite(const Shelf& other) const {
  const auto raw_left = values();
  const auto operands = label_set_operands_(raw_left, other);
  const auto& left = operands.left;
  const auto& right = operands.right;
  if (operands.dtype_preserving) {
    if (const auto ids = label_cell_ids_(left, right)) {
      std::vector<char> seen(static_cast<std::size_t>(ids->groups), 0);
      std::vector<std::int64_t> left_indices, right_indices;
      for (std::size_t row = 0; row < ids->left.size(); ++row) {
        auto& flag = seen[static_cast<std::size_t>(ids->left[row])];
        if (!flag) { flag = 1; left_indices.push_back(static_cast<std::int64_t>(row)); }
      }
      for (std::size_t row = 0; row < ids->right.size(); ++row) {
        auto& flag = seen[static_cast<std::size_t>(ids->right[row])];
        if (!flag) { flag = 1; right_indices.push_back(static_cast<std::int64_t>(row)); }
      }
      return label_concat_reset_(left, left_indices, right, right_indices, "unite");
    }
  }
  std::unordered_set<std::string> seen;
  seen.reserve(static_cast<std::size_t>(left.size() + right.size()));
  std::vector<std::string> fallback;
  fallback.reserve(static_cast<std::size_t>(left.size() + right.size()));
  std::vector<std::int64_t> left_indices;
  std::vector<std::int64_t> right_indices;
  left_indices.reserve(static_cast<std::size_t>(left.size()));
  right_indices.reserve(static_cast<std::size_t>(right.size()));
  for (std::int64_t row = 0; row < left.size(); ++row) {
    auto key = label_key_at_(left, row);
    if (seen.insert(key).second) {
      if (operands.dtype_preserving) {
        left_indices.push_back(row);
      } else {
        fallback.push_back(std::move(key));
      }
    }
  }
  for (std::int64_t row = 0; row < right.size(); ++row) {
    auto key = label_key_at_(right, row);
    if (seen.insert(key).second) {
      if (operands.dtype_preserving) {
        right_indices.push_back(row);
      } else {
        fallback.push_back(std::move(key));
      }
    }
  }
  if (!operands.dtype_preserving) {
    return make_label_note_shelf_(fallback, "unite");
  }
  return label_concat_reset_(left, left_indices, right, right_indices, "unite");
}

Shelf ShelfLabelAccessor::intersect(const Shelf& other) const {
  const auto raw_left = values();
  const auto operands = label_set_operands_(raw_left, other);
  const auto& left = operands.left;
  const auto& right = operands.right;
  if (operands.dtype_preserving) {
    if (const auto ids = label_cell_ids_(left, right)) {
      std::vector<char> in_right(static_cast<std::size_t>(ids->groups), 0), seen(static_cast<std::size_t>(ids->groups), 0);
      for (const auto g : ids->right) in_right[static_cast<std::size_t>(g)] = 1;
      std::vector<std::int64_t> left_indices;
      for (std::size_t row = 0; row < ids->left.size(); ++row) {
        const auto g = static_cast<std::size_t>(ids->left[row]);
        if ( in_right[g] && !seen[g]) { seen[g] = 1; left_indices.push_back(static_cast<std::int64_t>(row)); }
      }
      return label_take_reset_(left, left_indices).name("intersect");
    }
  }
  const auto right_keys = label_key_set_(right);
  std::unordered_set<std::string> seen;
  seen.reserve(static_cast<std::size_t>(left.size()));
  std::vector<std::string> fallback;
  std::vector<std::int64_t> left_indices;
  for (std::int64_t row = 0; row < left.size(); ++row) {
    auto key = label_key_at_(left, row);
    if (right_keys.contains(key) && seen.insert(key).second) {
      if (operands.dtype_preserving) {
        left_indices.push_back(row);
      } else {
        fallback.push_back(std::move(key));
      }
    }
  }
  if (!operands.dtype_preserving) {
    return make_label_note_shelf_(fallback, "intersect");
  }
  return label_take_reset_(left, left_indices).name("intersect");
}

Shelf ShelfLabelAccessor::diff(const Shelf& other) const {
  const auto raw_left = values();
  const auto operands = label_set_operands_(raw_left, other);
  const auto& left = operands.left;
  const auto& right = operands.right;
  if (operands.dtype_preserving) {
    if (const auto ids = label_cell_ids_(left, right)) {
      std::vector<char> in_right(static_cast<std::size_t>(ids->groups), 0), seen(static_cast<std::size_t>(ids->groups), 0);
      for (const auto g : ids->right) in_right[static_cast<std::size_t>(g)] = 1;
      std::vector<std::int64_t> left_indices;
      for (std::size_t row = 0; row < ids->left.size(); ++row) {
        const auto g = static_cast<std::size_t>(ids->left[row]);
        if (! in_right[g] && !seen[g]) { seen[g] = 1; left_indices.push_back(static_cast<std::int64_t>(row)); }
      }
      return label_take_reset_(left, left_indices).name("diff");
    }
  }
  const auto right_keys = label_key_set_(right);
  std::unordered_set<std::string> seen;
  seen.reserve(static_cast<std::size_t>(left.size()));
  std::vector<std::string> fallback;
  std::vector<std::int64_t> left_indices;
  for (std::int64_t row = 0; row < left.size(); ++row) {
    auto key = label_key_at_(left, row);
    if (!right_keys.contains(key) && seen.insert(key).second) {
      if (operands.dtype_preserving) {
        left_indices.push_back(row);
      } else {
        fallback.push_back(std::move(key));
      }
    }
  }
  if (!operands.dtype_preserving) {
    return make_label_note_shelf_(fallback, "diff");
  }
  return label_take_reset_(left, left_indices).name("diff");
}

Shelf ShelfLabelAccessor::symdiff(const Shelf& other) const {
  const auto raw_left = values();
  const auto operands = label_set_operands_(raw_left, other);
  const auto& left = operands.left;
  const auto& right = operands.right;
  if (operands.dtype_preserving) {
    if (const auto ids = label_cell_ids_(left, right)) {
      std::vector<char> in_left(static_cast<std::size_t>(ids->groups), 0), in_right(static_cast<std::size_t>(ids->groups), 0), seen(static_cast<std::size_t>(ids->groups), 0);
      for (const auto g : ids->left) in_left[static_cast<std::size_t>(g)] = 1;
      for (const auto g : ids->right) in_right[static_cast<std::size_t>(g)] = 1;
      std::vector<std::int64_t> left_indices, right_indices;
      for (std::size_t row = 0; row < ids->left.size(); ++row) {
        const auto g = static_cast<std::size_t>(ids->left[row]);
        if (!in_right[g] && !seen[g]) { seen[g] = 1; left_indices.push_back(static_cast<std::int64_t>(row)); }
      }
      for (std::size_t row = 0; row < ids->right.size(); ++row) {
        const auto g = static_cast<std::size_t>(ids->right[row]);
        if (!in_left[g] && !seen[g]) { seen[g] = 1; right_indices.push_back(static_cast<std::int64_t>(row)); }
      }
      return label_concat_reset_(left, left_indices, right, right_indices, "symdiff");
    }
  }
  const auto left_keys = label_key_set_(left);
  const auto right_keys = label_key_set_(right);
  std::unordered_set<std::string> seen;
  seen.reserve(static_cast<std::size_t>(left.size() + right.size()));
  std::vector<std::string> fallback;
  std::vector<std::int64_t> left_indices;
  std::vector<std::int64_t> right_indices;
  for (std::int64_t row = 0; row < left.size(); ++row) {
    auto key = label_key_at_(left, row);
    if (!right_keys.contains(key) && seen.insert(key).second) {
      if (operands.dtype_preserving) {
        left_indices.push_back(row);
      } else {
        fallback.push_back(std::move(key));
      }
    }
  }
  for (std::int64_t row = 0; row < right.size(); ++row) {
    auto key = label_key_at_(right, row);
    if (!left_keys.contains(key) && seen.insert(key).second) {
      if (operands.dtype_preserving) {
        right_indices.push_back(row);
      } else {
        fallback.push_back(std::move(key));
      }
    }
  }
  if (!operands.dtype_preserving) {
    return make_label_note_shelf_(fallback, "symdiff");
  }
  return label_concat_reset_(left, left_indices, right, right_indices, "symdiff");
}

Shelf ShelfLabelAccessor::find(const Shelf& targets) const {
  const auto labels = values();
  const auto& target_labels = targets;
  if (const auto ids = label_cell_ids_(labels, target_labels)) {
    std::vector<std::int64_t> first(static_cast<std::size_t>(ids->groups), -1);
    for (std::size_t row = ids->left.size(); row-- > 0;) first[static_cast<std::size_t>(ids->left[row])] = static_cast<std::int64_t>(row);
    std::vector<std::int64_t> found;
    found.reserve(ids->right.size());
    for (const auto g : ids->right) found.push_back(first[static_cast<std::size_t>(g)]);
    return make_position_shelf_(found, &target_labels).name("find");
  }
  const auto positions_by_key = label_positions_by_key_(labels);
  std::vector<std::int64_t> positions;
  positions.reserve(static_cast<std::size_t>(target_labels.size()));
  for (std::int64_t row = 0; row < target_labels.size(); ++row) {
    const auto key = label_key_at_(target_labels, row);
    const auto it = positions_by_key.find(key);
    positions.push_back(it == positions_by_key.end() || it->second.empty() ? -1 : it->second.front());
  }
  return make_position_shelf_(positions, &target_labels).name("find");
}

Shelf ShelfLabelAccessor::pos(double value) const {
  const auto singleton = Shelf(pluss::make_series({value}));
  return pos(label_key_at_(singleton, 0));
}

Shelf ShelfLabelAccessor::pos(std::string_view value) const {
  const auto labels = values();
  std::vector<std::int64_t> positions;
  for (std::int64_t row = 0; row < labels.size(); ++row) {
    if (label_key_at_(labels, row) == value) {
      positions.push_back(row);
    }
  }
  PLUSS_CHECK(!positions.empty(), "Shelf::label().pos: label not found");
  return make_position_shelf_(positions).name("pos");
}

Shelf ShelfLabelAccessor::slice(std::string_view start, std::string_view stop) const {
  const auto labels = values();
  std::optional<std::int64_t> begin;
  std::optional<std::int64_t> end;
  for (std::int64_t row = 0; row < labels.size(); ++row) {
    const auto key = label_key_at_(labels, row);
    if (!begin.has_value() && key == start) {
      begin = row;
    }
    if (key == stop) {
      end = row;
    }
  }
  PLUSS_CHECK(begin.has_value(), "Shelf::label().slice: start label not found");
  PLUSS_CHECK(end.has_value(), "Shelf::label().slice: stop label not found");
  PLUSS_CHECK(*begin <= *end, "Shelf::label().slice: start label occurs after stop label");
  return labels.slice(*begin, *end + 1).name("slice");
}

Shelf ShelfLabelAccessor::fillnull(double value) const {
  return base_.caselbl(base_.caselbl().fillnull(value));
}

Shelf ShelfLabelAccessor::fillnull(std::string_view value) const {
  return base_.caselbl(base_.caselbl().fillnull(value));
}

Shelf ShelfLabelAccessor::fillnull(const pluss::Timeline& value) const {
  return base_.caselbl(base_.caselbl().fillnull(value));
}

Shelf ShelfLabelAccessor::fillnull(const pluss::Duration& value) const {
  return base_.caselbl(base_.caselbl().fillnull(value));
}

Shelf ShelfLabelAccessor::duplicated(bool keep_first, bool keep_last) const {
  const auto labels = values();
  return labels.duplicated(keep_first, keep_last).label().set(labels).name("duplicated");
}

Shelf ShelfLabelAccessor::repeated() const {
  const auto labels = values();
  return labels.repeated().label().set(labels).name("repeated");
}

Shelf ShelfLabelAccessor::distinct(bool dropnull) const {
  return values().distinct(dropnull).name("distinct");
}

Shelf ShelfLabelAccessor::freq(std::int64_t top_n, bool dropnull) const {
  return detail::freq_count_shelf(values(), top_n, dropnull, "freq");
}

Shelf ShelfLabelAccessor::has(const Shelf& values) const {
  const auto labels = this->values();
  return labels.has(values).label().set(labels).name("has");
}

Shelf ShelfLabelAccessor::isnull() const {
  const auto labels = values();
  return labels.isnull().label().set(labels).name("isnull");
}

Shelf ShelfLabelAccessor::notnull() const {
  const auto labels = values();
  return labels.notnull().label().set(labels).name("notnull");
}

Shelf ShelfLabelAccessor::map(const std::function<ShelfValue(const ShelfValue&)>& fn) const {
  return base_.caselbl(values().map(fn));
}

Shelf ShelfLabelAccessor::take(pluss::msharp::RangeView::Int indices) const {
  std::vector<std::int64_t> owned;
  owned.reserve(indices.size());
  for (const auto idx : indices) {
    owned.push_back(idx);
  }
  return values().take(std::span<const std::int64_t>(owned.data(), owned.size()));
}

Shelf ShelfLabelAccessor::slice(std::int64_t start, std::int64_t stop) const {
  return values().slice(start, stop);
}

Shelf ShelfLabelAccessor::sort(bool ascending, bool nulls_last) const {
  const auto labels = values();
  std::vector<std::int64_t> positions(static_cast<std::size_t>(labels.size()));
  std::iota(positions.begin(), positions.end(), static_cast<std::int64_t>(0));
  const auto sorted = labels.label().set(Shelf(pluss::make_series(positions))).arrange(ascending, nulls_last);
  return base_.take(sorted.label().values().as_series().host<std::int64_t>());
}

bool ShelfLabelAccessor::monotonic(bool ascending, bool strict, bool nulls_last) const {
  const auto labels = values();
  if (labels.kind() == ShelfKind::Series && !detail::has_mask(labels) && labels.as_series().is_cpu() &&
      labels.as_series().dim() == 1 && labels.as_series().scalar_type() == pluss::codem::ScalarType::Int64) {
    const auto cells = labels.as_series().contiguous();
    const auto* x = reinterpret_cast<const std::int64_t*>(cells.raw_data());
    for (std::int64_t row = 1; row < cells.numel(); ++row) {
      const auto a = x[row - 1];
      const auto b = x[row];
      if (ascending ? (strict ? a >= b : a > b) : (strict ? a <= b : a < b)) {
        return false;
      }
    }
    return true;
  }
  for (std::int64_t row = 1; row < labels.size(); ++row) {
    const auto cmp = detail::compare_rows(labels, row - 1, row, nulls_last);
    if (ascending) {
      if (strict ? cmp >= 0 : cmp > 0) {
        return false;
      }
    } else if (strict ? cmp <= 0 : cmp < 0) {
      return false;
    }
  }
  return true;
}

Shelf Shelf::align(const Shelf& target_labels, const AlignOptions& options) const {
  return align_shelf_to_label_values_(*this, target_labels, options, "Shelf::align");
}

bool Shelf::named() const {
  return impl_ref_().display_name_.has_value();
}

std::string Shelf::name() const {
  const auto& src = impl_ref_();
  PLUSS_CHECK(src.display_name_.has_value(), "Shelf::name: name is not set");
  return *src.display_name_;
}

Shelf Shelf::name(std::string value) const {
  const auto& src = impl_ref_();
  PLUSS_CHECK(!value.empty(), "Shelf::name(value): name must not be empty");
  return Shelf(build_impl(src.payload_,
                           src.validity_mask_,
                           src.display_labels_,
                           std::move(value),
                           src.label_kind_));
}

Shelf Shelf::unname() const {
  const auto& src = impl_ref_();
  return Shelf(build_impl(src.payload_,
                           src.validity_mask_,
                           src.display_labels_,
                           std::nullopt,
                           src.label_kind_));
}

Shelf Shelf::with_mask(const pluss::Series& validity_mask) const {
  const auto& src = impl_ref_();
  return Shelf(build_impl(src.payload_,
                           validity_mask,
                           src.display_labels_,
                           src.display_name_,
                           src.label_kind_));
}

Shelf& Shelf::with_mask_(const pluss::Series& validity_mask) {
  auto& w = mut_impl_();
  validate_validity_mask(validity_mask, w.size_);
  w.validity_mask_ = validity_mask;
  return *this;
}

Shelf Shelf::clear_mask() const {
  const auto& src = impl_ref_();
  return Shelf(build_impl(src.payload_,
                           std::nullopt,
                           src.display_labels_,
                           src.display_name_,
                           src.label_kind_));
}

Shelf& Shelf::clear_mask_() {
  auto& w = mut_impl_();
  w.validity_mask_.reset();
  return *this;
}

Shelf Shelf::isnull() const {
  auto out = Shelf(shelf_non_missing_mask(*this).logical_not());
  return detail::has_labels(*this)
             ? detail::with_labels(out, detail::display_labels(*this))
             : out;
}

Shelf Shelf::notnull() const {
  auto out = Shelf(shelf_non_missing_mask(*this));
  return detail::has_labels(*this)
             ? detail::with_labels(out, detail::display_labels(*this))
             : out;
}

Shelf Shelf::isnan() const { return shelf_nonfinite_mask(*this, nonfinite::Kind::Nan, false); }
namespace {
std::int64_t shelf_count_flags(const Shelf& flags) {
  if (flags.size() == 0) {
    return 0;
  }
  return flags.as_series().count(true).template host<std::int64_t>().front();  // counted in place, no Int64 copy
}
}  // namespace

std::int64_t Shelf::nnull() const {
  if (const auto observed = detail::observed_count_of(*this)) return size() - *observed;
  return shelf_count_flags(isnull());
}
namespace {

// The number of observed floating cells of a CPU column that satisfy `test`, counted where the cells are; nothing for another column.
template <class Test>
std::optional<std::int64_t> count_floating_cells_(const Shelf& shelf, Test test) {
  if (shelf.kind() != ShelfKind::Series) return std::nullopt;
  const auto series = shelf.as_series();
  if (!series.is_cpu() || !series.is_contiguous() || series.dim() != 1) return std::nullopt;
  const bool is64 = series.scalar_type() == pluss::codem::ScalarType::Float64;
  if (!is64 && series.scalar_type() != pluss::codem::ScalarType::Float32) return std::nullopt;
  pluss::Series flags = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(shelf)) {
    flags = detail::validity_mask(shelf)->contiguous();
    if (!flags.is_cpu()) return std::nullopt;
    ok = reinterpret_cast<const bool*>(flags.raw_data());
  }
  const auto n = series.numel();
  std::int64_t total = 0;
  const auto scan = [&](const auto* v) {
    if (ok == nullptr) {
      for (std::int64_t i = 0; i < n; ++i) total += test(v[i]) ? 1 : 0;
    } else {
      for (std::int64_t i = 0; i < n; ++i) total += (test(v[i]) & ok[i]) ? 1 : 0;
    }
  };
  if (is64) scan(reinterpret_cast<const double*>(series.raw_data()));
  else scan(reinterpret_cast<const float*>(series.raw_data()));
  return total;
}

}  // namespace

std::int64_t Shelf::nnan() const {
  if (const auto direct = count_floating_cells_(*this, [](auto x) { return x != x; })) return *direct;
  return shelf_count_flags(isnan());
}
std::int64_t Shelf::nposinf() const {
  if (const auto direct = count_floating_cells_(*this, [](auto x) { return x == std::numeric_limits<decltype(x)>::infinity(); })) return *direct;
  return shelf_count_flags(isposinf());
}
std::int64_t Shelf::nneginf() const {
  if (const auto direct = count_floating_cells_(*this, [](auto x) { return x == -std::numeric_limits<decltype(x)>::infinity(); })) return *direct;
  return shelf_count_flags(isneginf());
}

Shelf Shelf::notnan() const { return shelf_nonfinite_mask(*this, nonfinite::Kind::Nan, true); }
Shelf Shelf::isinf() const { return shelf_nonfinite_mask(*this, nonfinite::Kind::Inf, false); }
Shelf Shelf::isposinf() const { return shelf_nonfinite_mask(*this, nonfinite::Kind::PosInf, false); }
Shelf Shelf::isneginf() const { return shelf_nonfinite_mask(*this, nonfinite::Kind::NegInf, false); }
Shelf Shelf::notinf() const { return shelf_nonfinite_mask(*this, nonfinite::Kind::Inf, true); }
Shelf Shelf::dropnan() const { return shelf_drop_nonfinite(*this, nonfinite::Kind::Nan); }
Shelf Shelf::dropinvalid() const {
  const auto good = invalid().as_series().to(pluss::codem::ScalarType::Bool).logical_not();
  const auto keep = detail::true_positions(good, size());
  return static_cast<std::int64_t>(keep.size()) == size() ? *this : take(keep);
}

Shelf Shelf::fillinvalid(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Shelf::fillinvalid");
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::fillinvalid is only valid for Series payload");
  return fillnull(value).fillnan(value).fillinf(value);
}

Shelf Shelf::dropinf() const { return shelf_drop_nonfinite(*this, nonfinite::Kind::Inf); }
Shelf Shelf::dropposinf() const { return shelf_drop_nonfinite(*this, nonfinite::Kind::PosInf); }
Shelf Shelf::dropneginf() const { return shelf_drop_nonfinite(*this, nonfinite::Kind::NegInf); }
Shelf Shelf::fillnan(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Shelf::fillnan"); return shelf_fill_nonfinite(*this, nonfinite::Kind::Nan, value); }
Shelf Shelf::fillinf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Shelf::fillinf"); return shelf_fill_nonfinite(*this, nonfinite::Kind::Inf, value); }
Shelf Shelf::fillposinf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Shelf::fillposinf"); return shelf_fill_nonfinite(*this, nonfinite::Kind::PosInf, value); }
Shelf Shelf::fillneginf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Shelf::fillneginf"); return shelf_fill_nonfinite(*this, nonfinite::Kind::NegInf, value); }

Shelf Shelf::isfinite() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::isfinite is only valid for Series payload");
  auto finite = as_series().isfinite();
  if (has_mask()) {
    finite = finite.logical_and(notnull().as_series());
  }
  return Shelf(finite);
}

Shelf Shelf::invalid() const {
  Shelf out;
  if (kind() == ShelfKind::Series) {
    auto invalid = as_series().isfinite().logical_not();
    invalid = invalid.logical_or(isnull().as_series().to(invalid.platform()));
    out = Shelf(invalid);
  } else {
    out = isnull();
  }
  return detail::has_labels(*this)
             ? detail::with_labels(out, detail::display_labels(*this))
             : out;
}

Shelf Shelf::fillnull(double value) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::fillnull(double) is only valid for Series payload");
  const auto missing = notnull().as_series().logical_not();
  if (!has_mask()) {
    return *this;
  }
  auto base = as_series();
  // A whole-number column filled with a fractional value is widened to Float64: truncating 78.75 to 78 would change the fill silently.
  // A whole-number fill keeps the column's dtype.
  if (!base.dtype().is_floating() && !base.dtype().is_complex() && value != std::trunc(value)) {
    base = base.to(base.platform() == pluss::codem::Platform::CPU ? pluss::codem::ScalarType::Float64 : pluss::codem::ScalarType::Float32);
  }
  auto out = pluss::series::where(missing, value, base);
  return Shelf(out, std::nullopt);
}

Shelf Shelf::fillnull(std::string_view value) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::fillnull(string) is only valid for Note payload");
  if (!has_mask()) {
    return *this;
  }
  const auto valid = validity_mask()->host<bool>();
  std::vector<std::string> values;
  values.reserve(static_cast<std::size_t>(size()));
  for (std::int64_t i = 0; i < size(); ++i) {
    const auto idx = static_cast<std::size_t>(i);
    if (valid[idx]) {
      values.emplace_back(as_note().at(i));
    } else {
      values.emplace_back(value);
    }
  }
  return Shelf(rebuild_note_like(as_note(), values), std::nullopt);
}

Shelf Shelf::fillnull(const pluss::Timeline& value) const {
  PLUSS_CHECK(kind() == ShelfKind::Timeline,
              "Shelf::fillnull(Timeline) is only valid for Timeline payload");
  PLUSS_CHECK(value.defined(), "Shelf::fillnull(Timeline): replacement value is undefined");
  PLUSS_CHECK(value.numel() == 1, "Shelf::fillnull(Timeline): replacement value must be scalar (numel == 1)");
  if (!has_mask()) {
    return *this;
  }

  return Shelf(as_timeline().where(*validity_mask(), value), std::nullopt);
}

Shelf Shelf::fillnull(const pluss::Duration& value) const {
  PLUSS_CHECK(kind() == ShelfKind::Duration,
              "Shelf::fillnull(Duration) is only valid for Duration payload");
  PLUSS_CHECK(value.defined() && value.numel() == 1,
              "Shelf::fillnull(Duration): replacement must contain exactly one value");
  const auto replacement_nanos = value.host().front();
  PLUSS_CHECK(replacement_nanos != pluss::Duration::kNaT,
              "Shelf::fillnull(Duration): replacement cannot be NaT");
  const auto replacement = pluss::duration::nanos(replacement_nanos);
  auto filled = as_duration().fill_nat(replacement);
  if (has_mask()) {
    filled = filled.where(*validity_mask(), replacement);
  }
  return Shelf(std::move(filled), std::nullopt);
}

namespace {

pluss::Series shelf_put_mask_(const Shelf& bool_mask,
                               std::int64_t expected_size,
                               std::string_view where) {
  PLUSS_CHECK(bool_mask.defined(), std::string(where) + ": mask is undefined");
  PLUSS_CHECK(bool_mask.kind() == ShelfKind::Series, std::string(where) + ": mask must be a Series shelf");
  const auto& mask = bool_mask.as_series();
  check_bool_mask(mask, expected_size, where);
  return mask;
}

void validate_shelf_put_value_(const Shelf& base,
                                const Shelf& value,
                                std::string_view where) {
  PLUSS_CHECK(value.defined(), std::string(where) + ": replacement value is undefined");
  PLUSS_CHECK(value.kind() == base.kind(),
              std::string(where) + ": replacement kind must match target shelf kind");
  PLUSS_CHECK(value.size() == 1 || value.size() == base.size(),
              std::string(where) + ": replacement value must be scalar-like or match target length");
}

std::optional<pluss::Series> nullify_matches_mask(const Shelf& t,
                                                  const pluss::Series& matches,
                                                  bool& changed);

} // namespace

Shelf Shelf::put(const Shelf& bool_mask, const Shelf& value) const {
  const auto aligned_mask = align_shelf_to_cases_(bool_mask, *this, "Shelf::put(mask)");
  const auto aligned_value = align_shelf_to_cases_(value, *this, "Shelf::put(value)", true);
  const auto mask = shelf_put_mask_(aligned_mask, size(), "Shelf::put");
  validate_shelf_put_value_(*this, aligned_value, "Shelf::put");

  if (kind() == ShelfKind::Note) {
    const auto hit = mask.host<bool>();
    auto out_valid = notnull().as_series().host<bool>();
    std::vector<std::string> out_values;
    out_values.reserve(static_cast<std::size_t>(size()));
    const bool scalar_value = aligned_value.size() == 1;
    for (std::int64_t i = 0; i < size(); ++i) {
        const auto idx = static_cast<std::size_t>(i);
      if (hit[idx]) {
        const auto rhs_row = scalar_value ? static_cast<std::int64_t>(0) : i;
        out_values.emplace_back(aligned_value.as_note().at(rhs_row));
        out_valid[idx] = detail::valid_at(aligned_value, rhs_row);
      } else {
        out_values.emplace_back(as_note().at(i));
      }
    }
    return Shelf(rebuild_note_like(as_note(), out_values), optional_mask_from_valid(out_valid));
  }

  // Numbers of one type on the host, a value for every row: one pass writes the chosen cells and the validity of the result.
  if (kind() == ShelfKind::Series && aligned_value.kind() == ShelfKind::Series && size() == aligned_value.size() && size() > 1) {
    const auto base = as_series();
    const auto rhs = aligned_value.as_series();
    if (base.is_cpu() && rhs.is_cpu() && mask.is_cpu() && base.dim() == 1 && rhs.dim() == 1 && base.scalar_type() == rhs.scalar_type()) {
      const auto n = base.numel();
      const auto width = static_cast<std::size_t>(base.dtype().itemsize);
      const auto base_cells = base.contiguous();
      const auto rhs_cells = rhs.contiguous();
      const auto hit_flags = mask.contiguous();
      const auto* hit = reinterpret_cast<const bool*>(hit_flags.raw_data());
      auto out = base_cells.clone();
      auto* out_bytes = reinterpret_cast<std::byte*>(out.raw_data());
      const auto* rhs_bytes = reinterpret_cast<const std::byte*>(rhs_cells.raw_data());
      pluss::Series base_valid = pluss::series::undefined();
      pluss::Series rhs_valid = pluss::series::undefined();
      if (has_mask()) base_valid = notnull().as_series().contiguous();
      if (aligned_value.has_mask()) rhs_valid = aligned_value.notnull().as_series().contiguous();
      const bool* bv = base_valid.defined() ? reinterpret_cast<const bool*>(base_valid.raw_data()) : nullptr;
      const bool* rv = rhs_valid.defined() ? reinterpret_cast<const bool*>(rhs_valid.raw_data()) : nullptr;
      auto valid = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
      auto* now = reinterpret_cast<bool*>(valid.raw_data());
      bool all_valid = true;
      for (std::int64_t i = 0; i < n; ++i) {
        if (hit[i]) {
          std::memcpy(out_bytes + static_cast<std::size_t>(i) * width, rhs_bytes + static_cast<std::size_t>(i) * width, width);
          now[i] = rv == nullptr || rv[i];
        } else {
          now[i] = bv == nullptr || bv[i];
        }
        all_valid = all_valid && now[i];
      }
      auto result = all_valid ? Shelf(out) : Shelf(out, valid);
      if (detail::has_labels(*this)) {
        result = detail::with_label_kind(detail::with_labels(result, detail::display_labels(*this)), detail::label_kind(*this));
      }
      return result;
    }
  }
  return select({aligned_mask}, {aligned_value}, *this);
}

Shelf Shelf::put(const Shelf& bool_mask, double value) const {
  if (kind() == ShelfKind::Series) {
    const auto& s = as_series();
    return put(bool_mask, Shelf(pluss::series::full({1}, value, s.scalar_type(), s.platform())));
  }
  return put(bool_mask, Shelf(pluss::make_series(std::vector<double>{value}, {1})));
}

Shelf Shelf::put(const Shelf& bool_mask, std::string_view value) const {
  return put(bool_mask, Shelf(pluss::make_note(std::vector<std::string>{std::string(value)})));
}

Shelf Shelf::put(const Shelf& bool_mask, pluss::null_t) const {
  const auto aligned_mask = align_shelf_to_cases_(bool_mask, *this, "Shelf::put(mask)");
  const auto mask = shelf_put_mask_(aligned_mask, size(), "Shelf::put");
  bool changed = false;
  const auto new_mask = nullify_matches_mask(*this, mask, changed);
  if (!changed) {
    return *this;
  }

  switch (kind()) {
    case ShelfKind::Series:
      return Shelf(as_series(), new_mask);
    case ShelfKind::Note:
      return Shelf(as_note(), new_mask);
    case ShelfKind::Timeline:
      return Shelf(as_timeline(), new_mask);
    default:
      PLUSS_FAIL("Shelf::put(null): unsupported payload kind");
  }
}

Shelf Shelf::select(pluss::msharp::RangeView::Of<Shelf> conditions,
                      pluss::msharp::RangeView::Of<Shelf> choices,
                      const Shelf& default_value) {
  PLUSS_CHECK(!conditions.empty(), "Shelf::select: at least one condition is required");
  PLUSS_CHECK(conditions.size() == choices.size(),
              "Shelf::select: condition/choice count mismatch");
  PLUSS_CHECK(default_value.defined(), "Shelf::select: default value is undefined");

  const auto out_kind = choices[0].kind();
  PLUSS_CHECK(default_value.kind() == out_kind,
              "Shelf::select: default value kind must match choice kind");

  std::vector<pluss::Series> cond_masks;
  cond_masks.reserve(conditions.size());
  for (const auto& cond : conditions) {
    PLUSS_CHECK(cond.defined(), "Shelf::select: condition is undefined");
    PLUSS_CHECK(cond.kind() == ShelfKind::Series,
                "Shelf::select: conditions must be Series-backed boolean masks");
    PLUSS_CHECK(cond.as_series().scalar_type() == pluss::codem::ScalarType::Bool,
                "Shelf::select: conditions must use Bool dtype");
    cond_masks.push_back(cond.as_series());
  }
  const auto output_size = cond_masks.front().numel();
  for (const auto& mask : cond_masks) {
    PLUSS_CHECK(mask.numel() == output_size,
                "Shelf::select: all conditions must have the same length");
  }

  auto validity_series = [](const Shelf& t) -> pluss::Series {
    if (t.has_mask()) {
      return t.notnull().as_series();
    }
    return pluss::series::ones({1}, pluss::codem::ScalarType::Bool);
  };

  std::vector<pluss::Series> choice_validity;
  choice_validity.reserve(choices.size());
  for (const auto& choice : choices) {
    PLUSS_CHECK(choice.defined(), "Shelf::select: choice is undefined");
    PLUSS_CHECK(choice.kind() == out_kind,
                "Shelf::select: all choices must use the same payload kind");
    PLUSS_CHECK(choice.size() == 1 || choice.size() == output_size,
                "Shelf::select: each choice must be scalar-like or match condition length");
    choice_validity.push_back(validity_series(choice));
  }
  PLUSS_CHECK(default_value.size() == 1 || default_value.size() == output_size,
              "Shelf::select: default value must be scalar-like or match condition length");

  auto expand_validity = [](const pluss::Series& valid, std::int64_t output_size) {
    if (valid.numel() == output_size) {
      return valid;
    }
    PLUSS_CHECK(valid.numel() == 1,
                "Shelf::select: validity mask must match output size or be scalar-like");
    const bool keep = valid.host<bool>()[0];
    return pluss::series::full(
        {output_size},
        keep ? 1.0 : 0.0,
        pluss::codem::ScalarType::Bool,
        valid.platform());
  };

  switch (out_kind) {
    case ShelfKind::Series: {
      std::vector<pluss::Series> payloads;
      payloads.reserve(choices.size());
      for (const auto& choice : choices) {
        payloads.push_back(choice.as_series());
      }
      auto out = pluss::series::branch(
          pluss::msharp::RangeView::Of<pluss::Series>(cond_masks),
          pluss::msharp::RangeView::Of<pluss::Series>(payloads),
          default_value.as_series());

      // Without a missing cell in any choice or in the default the result has none either: the validity is not computed.
      const bool any_missing_cells = default_value.has_mask() || std::any_of(choices.begin(), choices.end(), [](const Shelf& c) { return c.has_mask(); });
      if (!any_missing_cells) {
        return Shelf(out, std::nullopt);
      }
      std::vector<pluss::Series> expanded_validity;
      expanded_validity.reserve(choice_validity.size());
      for (const auto& valid : choice_validity) {
        expanded_validity.push_back(expand_validity(valid, out.numel()));
      }
      const auto out_valid = optional_mask_from_valid(
          pluss::series::branch(
              pluss::msharp::RangeView::Of<pluss::Series>(cond_masks),
              pluss::msharp::RangeView::Of<pluss::Series>(expanded_validity),
              expand_validity(validity_series(default_value), out.numel()))
              .host<bool>());
      return Shelf(out, std::move(out_valid));
    }

    case ShelfKind::Timeline: {
      auto out = default_value.as_timeline();
      for (std::size_t i = conditions.size(); i > 0; --i) {
        out = choices[i - 1].as_timeline().where(cond_masks[i - 1], out);
      }

      std::vector<pluss::Series> expanded_validity;
      expanded_validity.reserve(choice_validity.size());
      for (const auto& valid : choice_validity) {
        expanded_validity.push_back(expand_validity(valid, out.numel()));
      }
      const auto out_valid = optional_mask_from_valid(
          pluss::series::branch(
              pluss::msharp::RangeView::Of<pluss::Series>(cond_masks),
              pluss::msharp::RangeView::Of<pluss::Series>(expanded_validity),
              expand_validity(validity_series(default_value), out.numel()))
              .host<bool>());
      return Shelf(out, std::move(out_valid));
    }

    case ShelfKind::Note: {
      std::vector<std::string> out_values;
      out_values.reserve(static_cast<std::size_t>(output_size));
      auto out_valid = expand_validity(validity_series(default_value), output_size).host<bool>();
      const bool default_scalar = default_value.size() == 1;
      for (std::int64_t i = 0; i < output_size; ++i) {
        out_values.emplace_back(default_value.as_note().at(default_scalar ? 0 : i));
      }

      std::vector<std::vector<bool>> cond_hits;
      cond_hits.reserve(cond_masks.size());
      for (const auto& cond_mask : cond_masks) {
        cond_hits.push_back(cond_mask.host<bool>());
      }

      for (std::size_t cond_idx = conditions.size(); cond_idx > 0; --cond_idx) {
        const auto& choice = choices[cond_idx - 1];
        const bool scalar_choice = choice.size() == 1;
        const auto choice_valid = expand_validity(choice_validity[cond_idx - 1], output_size).host<bool>();
        const auto& hits = cond_hits[cond_idx - 1];
        for (std::int64_t row = 0; row < output_size; ++row) {
          const auto row_idx = static_cast<std::size_t>(row);
          if (!hits[row_idx]) {
            continue;
          }
          const auto rhs_row = scalar_choice ? static_cast<std::int64_t>(0) : row;
          out_values[row_idx] = std::string(choice.as_note().at(rhs_row));
          out_valid[row_idx] = choice_valid[row_idx];
        }
      }

      return Shelf(rebuild_note_like(default_value.as_note(), out_values),
                    optional_mask_from_valid(out_valid));
    }
    default:
      PLUSS_FAIL("Shelf::select: unsupported payload kind");
  }
}

Shelf Shelf::select(pluss::msharp::RangeView::Of<Shelf> conditions,
                      pluss::msharp::RangeView::Of<Shelf> choices,
                      double default_value) {
  PLUSS_CHECK(!choices.empty(), "Shelf::select(double): at least one choice is required");
  PLUSS_CHECK(choices[0].kind() == ShelfKind::Series,
              "Shelf::select(double): choices must be Series-backed");
  return select(
      conditions,
      choices,
      Shelf(pluss::series::full(
          {1},
          default_value,
          choices[0].as_series().scalar_type(),
          choices[0].as_series().platform())));
}

Shelf Shelf::select(pluss::msharp::RangeView::Of<Shelf> conditions,
                      pluss::msharp::RangeView::Of<Shelf> choices,
                      std::string_view default_value) {
  return select(
      conditions,
      choices,
      Shelf(pluss::make_note(std::vector<std::string>{std::string(default_value)})));
}

Shelf Shelf::select(pluss::msharp::RangeView::Of<Shelf> conditions,
                      pluss::msharp::RangeView::Of<Shelf> choices,
                      const pluss::Timeline& default_value) {
  PLUSS_CHECK(default_value.defined(), "Shelf::select(Timeline): default value is undefined");
  PLUSS_CHECK(default_value.numel() == 1, "Shelf::select(Timeline): default value must be scalar-like");
  return select(
      conditions,
      choices,
      Shelf(pluss::make_timeline(
          std::vector<std::string>{std::string(default_value.to_note_iso().at(0))})));
}

Shelf Shelf::select(pluss::msharp::RangeView::Of<Shelf> conditions,
                      pluss::msharp::RangeView::Of<Shelf> choices,
                      pluss::null_t) {
  PLUSS_CHECK(!choices.empty(), "Shelf::select(null): at least one choice is required");
  const auto& seed = choices[0];
  if (seed.kind() == ShelfKind::Note) {
    std::vector<std::string> empty_values(
        static_cast<std::size_t>(seed.size()), std::string{});
    auto empty = Shelf(pluss::make_note(empty_values));
    return select(
        conditions,
        choices,
        empty.with_mask(
            pluss::series::zeros(
                {empty.size()}, pluss::codem::ScalarType::Bool)));
  }
  return select(
      conditions,
      choices,
      seed.with_mask(pluss::series::zeros({seed.size()}, pluss::codem::ScalarType::Bool)));
}

Shelf Shelf::abs() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::abs is only valid for Series payload");
  return Shelf(as_series().abs(), validity_mask());
}

Shelf Shelf::clip(double min_value, double max_value) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::clip is only valid for Series payload");
  return Shelf(as_series().clamp(min_value, max_value), validity_mask());
}

Shelf Shelf::round(std::int64_t decimals) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::round is only valid for Series payload");
  auto s = as_series();
  if (decimals == 0) {
    return Shelf(s.round(), validity_mask());
  }
  const auto scale = std::pow(10.0, static_cast<double>(decimals));
  return Shelf(s.mul(scale).round().div(scale), validity_mask());
}

Shelf Shelf::log() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::log is only valid for Series payload");
  auto s = as_series();
  if (s.scalar_type() != pluss::codem::ScalarType::Float16
      && s.scalar_type() != pluss::codem::ScalarType::BFloat16
      && s.scalar_type() != pluss::codem::ScalarType::Float32
      && s.scalar_type() != pluss::codem::ScalarType::Float64) {
    s = s.to(pluss::codem::ScalarType::Float64);
  }
  return Shelf(s.log(), validity_mask());
}

Shelf Shelf::exp() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::exp is only valid for Series payload");
  auto s = as_series();
  if (s.scalar_type() != pluss::codem::ScalarType::Float16
      && s.scalar_type() != pluss::codem::ScalarType::BFloat16
      && s.scalar_type() != pluss::codem::ScalarType::Float32
      && s.scalar_type() != pluss::codem::ScalarType::Float64) {
    s = s.to(pluss::codem::ScalarType::Float64);
  }
  return Shelf(s.exp(), validity_mask());
}

#define PLUSS_SHELF_FLOAT_UNARY(name)                                                          \
  Shelf Shelf::name() const {                                                                   \
    PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::" #name " is only valid for Series payload"); \
    auto s = as_series();                                                                       \
    if (s.scalar_type() != pluss::codem::ScalarType::Float16                                    \
        && s.scalar_type() != pluss::codem::ScalarType::BFloat16                                \
        && s.scalar_type() != pluss::codem::ScalarType::Float32                                 \
        && s.scalar_type() != pluss::codem::ScalarType::Float64) {                              \
      s = s.to(pluss::codem::ScalarType::Float64);                                              \
    }                                                                                           \
    return Shelf(s.name(), validity_mask());                                                    \
  }
PLUSS_SHELF_FLOAT_UNARY(sqrt)
PLUSS_SHELF_FLOAT_UNARY(sin)
PLUSS_SHELF_FLOAT_UNARY(cos)
PLUSS_SHELF_FLOAT_UNARY(tan)
PLUSS_SHELF_FLOAT_UNARY(asin)
PLUSS_SHELF_FLOAT_UNARY(acos)
PLUSS_SHELF_FLOAT_UNARY(atan)
PLUSS_SHELF_FLOAT_UNARY(sinh)
PLUSS_SHELF_FLOAT_UNARY(cosh)
PLUSS_SHELF_FLOAT_UNARY(tanh)
PLUSS_SHELF_FLOAT_UNARY(floor)
PLUSS_SHELF_FLOAT_UNARY(ceil)
PLUSS_SHELF_FLOAT_UNARY(trunc)
PLUSS_SHELF_FLOAT_UNARY(sign)
PLUSS_SHELF_FLOAT_UNARY(log10)
PLUSS_SHELF_FLOAT_UNARY(log2)
PLUSS_SHELF_FLOAT_UNARY(log1p)
PLUSS_SHELF_FLOAT_UNARY(expm1)
PLUSS_SHELF_FLOAT_UNARY(asinh)
PLUSS_SHELF_FLOAT_UNARY(acosh)
PLUSS_SHELF_FLOAT_UNARY(atanh)
PLUSS_SHELF_FLOAT_UNARY(reciprocal)
PLUSS_SHELF_FLOAT_UNARY(erf)
PLUSS_SHELF_FLOAT_UNARY(erfc)
PLUSS_SHELF_FLOAT_UNARY(lgamma)
PLUSS_SHELF_FLOAT_UNARY(sigmoid)

// The cube root keeps the sign, so a negative number has a real root. It is built from the logarithm of the size, which reads a
// whole-number column as Float64 first.
Shelf Shelf::cbrt() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::cbrt is only valid for Series payload");
  return sign().mul(abs().log().div(3.0).exp());
}

Shelf Shelf::exp2() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::exp2 is only valid for Series payload");
  return rpow(2.0);
}

// ln(p / (1 - p)); a value outside 0 .. 1 gives NaN and 0 or 1 give infinity, as the logarithm does.
Shelf Shelf::logit() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::logit is only valid for Series payload");
  return astype(pluss::codem::ScalarType::Float64).div(rsub(1.0)).log();
}

// The part after the point, with the sign of the value: -2.5 gives -0.5.
Shelf Shelf::frac() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::frac is only valid for Series payload");
  return sub(trunc());
}
#undef PLUSS_SHELF_FLOAT_UNARY

Shelf& Shelf::fillnull_(double value) {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::fillnull_(double) is only valid for Series payload");
  *this = fillnull(value);
  return *this;
}

Shelf& Shelf::fillnull_(std::string_view value) {
  *this = fillnull(value);
  return *this;
}

Shelf& Shelf::fillnull_(const pluss::Timeline& value) {
  *this = fillnull(value);
  return *this;
}

Shelf& Shelf::fillnull_(const pluss::Duration& value) {
  *this = fillnull(value);
  return *this;
}

ShelfView Shelf::head(std::int64_t n, bool render) const {
  const auto clipped = std::clamp<std::int64_t>(n, 0, size());
  auto out = slice(0, clipped);
  return ShelfView(std::move(out), render, "head");
}

ShelfView Shelf::tail(std::int64_t n, bool render) const {
  const auto clipped = std::clamp<std::int64_t>(n, 0, size());
  auto out = slice(size() - clipped, size());
  return ShelfView(std::move(out), render, "tail");
}

ShelfView Shelf::view(std::int64_t start, std::int64_t stop, bool render) const {
  auto out = slice(start, stop);
  return ShelfView(std::move(out), render, "view");
}

// The rows of the n largest (or smallest) observed cells of a numeric column on the CPU, in the order a stable sort gives (equal cells
// keep their order), followed by the missing cells in their order when fewer than n cells are observed: the same rows as sorting the
// whole column and taking the first n, found by selection. Nothing for another kind of column or one that holds a NaN.
std::optional<std::vector<std::int64_t>> top_rows_in_place(const Shelf& shelf, std::int64_t n, bool largest) {
  if (shelf.kind() != ShelfKind::Series) return std::nullopt;
  const auto series = shelf.as_series();
  if (!series.is_cpu() || !series.is_contiguous() || series.dim() != 1) return std::nullopt;
  const bool* ok = nullptr;
  pluss::Series valid = pluss::series::undefined();
  if (detail::has_mask(shelf)) {
    valid = detail::validity_mask(shelf)->contiguous();
    if (!valid.is_cpu()) return std::nullopt;
    ok = reinterpret_cast<const bool*>(valid.raw_data());
  }
  const auto size = series.numel();
  const auto pick = [&](auto sample) -> std::optional<std::vector<std::int64_t>> {
    using T = decltype(sample);
    const auto* v = reinterpret_cast<const T*>(series.raw_data());
    std::vector<std::int64_t> rows, missing;
    rows.reserve(static_cast<std::size_t>(size));
    for (std::int64_t i = 0; i < size; ++i) {
      if (ok != nullptr && !ok[i]) {
        missing.push_back(i);
        continue;
      }
      if constexpr (std::is_floating_point_v<T>) {
        if (v[i] != v[i]) return std::nullopt;
      }
      rows.push_back(i);
    }
    const auto before = [&](std::int64_t a, std::int64_t b) {
      return v[a] == v[b] ? a < b : (largest ? v[a] > v[b] : v[a] < v[b]);
    };
    const auto take = std::min<std::int64_t>(n, static_cast<std::int64_t>(rows.size()));
    if (take > 0 && take < static_cast<std::int64_t>(rows.size())) {
      std::nth_element(rows.begin(), rows.begin() + (take - 1), rows.end(), before);
    }
    std::sort(rows.begin(), rows.begin() + take, before);
    rows.resize(static_cast<std::size_t>(take));
    for (std::size_t k = 0; k < missing.size() && static_cast<std::int64_t>(rows.size()) < n; ++k) rows.push_back(missing[k]);
    return rows;
  };
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64: return pick(double{});
    case pluss::codem::ScalarType::Float32: return pick(float{});
    case pluss::codem::ScalarType::Int64: return pick(std::int64_t{});
    case pluss::codem::ScalarType::Int32: return pick(std::int32_t{});
    default: return std::nullopt;
  }
}

ShelfView Shelf::top(std::int64_t n, bool render) const {
  PLUSS_CHECK(n >= 0, "Shelf::top: n must be >= 0");
  const auto clipped = std::clamp<std::int64_t>(n, 0, size());
  if (const auto rows = top_rows_in_place(*this, clipped, true)) {
    return ShelfView(take(*rows), render, "top");
  }
  auto out = arrange(false, true).slice(0, clipped);
  return ShelfView(std::move(out), render, "top");
}

ShelfView Shelf::bottom(std::int64_t n, bool render) const {
  PLUSS_CHECK(n >= 0, "Shelf::bottom: n must be >= 0");
  const auto clipped = std::clamp<std::int64_t>(n, 0, size());
  if (const auto rows = top_rows_in_place(*this, clipped, false)) {
    return ShelfView(take(*rows), render, "bottom");
  }
  auto out = arrange(true, true).slice(0, clipped);
  return ShelfView(std::move(out), render, "bottom");
}

namespace {

std::optional<pluss::Series> append_validity_mask_(const Shelf& left,
                                                   const Shelf& right,
                                                   pluss::codem::Platform platform) {
  if (!detail::has_mask(left) && !detail::has_mask(right)) {
    return std::nullopt;
  }
  auto left_mask = detail::has_mask(left)
      ? *detail::validity_mask(left)
      : pluss::series::ones({left.size()}, pluss::codem::ScalarType::Bool, platform);
  auto right_mask = detail::has_mask(right)
      ? *detail::validity_mask(right)
      : pluss::series::ones({right.size()}, pluss::codem::ScalarType::Bool, platform);
  if (left_mask.platform() != platform) {
    left_mask = left_mask.to(platform);
  }
  if (right_mask.platform() != platform) {
    right_mask = right_mask.to(platform);
  }
  std::vector<pluss::Series> tail{right_mask};
  return left_mask.unite(tail, 0);
}

Shelf append_payload_(const Shelf& left, const Shelf& right, std::string_view where) {
  PLUSS_CHECK(left.kind() == right.kind(),
              std::string(where) + ": payload kinds must match");
  switch (left.kind()) {
    case ShelfKind::Series: {
      PLUSS_CHECK(left.as_series().scalar_type() == right.as_series().scalar_type(),
                  std::string(where) + ": Series dtypes must match");
      PLUSS_CHECK(left.as_series().platform() == right.as_series().platform(),
                  std::string(where) + ": Series platforms must match");
      std::vector<pluss::Series> tail{right.as_series()};
      auto values = left.as_series().unite(tail, 0);
      return Shelf(values, append_validity_mask_(left, right, values.platform()));
    }
    case ShelfKind::Note: {
      std::vector<std::string> values;
      values.reserve(static_cast<std::size_t>(left.size() + right.size()));
      for (const auto value : left.as_note().vector()) {
        values.emplace_back(value);
      }
      for (const auto value : right.as_note().vector()) {
        values.emplace_back(value);
      }
      return Shelf(pluss::make_note(values),
                    append_validity_mask_(left, right, pluss::codem::Platform::CPU));
    }
    case ShelfKind::Timeline: {
      PLUSS_CHECK(shelf_payload_platform_(left) == shelf_payload_platform_(right),
                  std::string(where) + ": Timeline platforms must match");
      auto values = left.as_timeline().concat(right.as_timeline());
      return Shelf(values, append_validity_mask_(left, right, shelf_payload_platform_(left)));
    }
    case ShelfKind::Duration: {
      auto values = left.as_duration().host();
      const auto right_values = right.as_duration().host();
      values.insert(values.end(), right_values.begin(), right_values.end());
      return Shelf(pluss::duration::nanos(values),
                    append_validity_mask_(left, right, pluss::codem::Platform::CPU));
    }
  }
  PLUSS_FAIL(std::string(where) + ": unsupported Shelf kind");
}

std::vector<std::int64_t> shelf_sample_indices_(std::int64_t total,
                                                 std::int64_t draw,
                                                 bool replace,
                                                 std::mt19937_64& rng) {
  std::vector<std::int64_t> idx;
  idx.reserve(static_cast<std::size_t>(draw));
  if (draw == 0 || total == 0) {
    return idx;
  }
  if (replace) {
    std::uniform_int_distribution<std::int64_t> dist(0, total - 1);
    for (std::int64_t i = 0; i < draw; ++i) {
      idx.push_back(dist(rng));
    }
    return idx;
  }

  idx.resize(static_cast<std::size_t>(total));
  std::iota(idx.begin(), idx.end(), std::int64_t{0});
  std::shuffle(idx.begin(), idx.end(), rng);
  idx.resize(static_cast<std::size_t>(draw));
  return idx;
}

} // namespace

Shelf Shelf::append(const Shelf& other) const {
  auto out = append_payload_(*this, other, "Shelf::append");
  PLUSS_CHECK(has_caselbl() == other.has_caselbl(),
              "Shelf::append: both Shelves must either have case labels or both be unlabeled");
  if (has_caselbl()) {
    out = out.caselbl(append_payload_(caselbl(), other.caselbl(), "Shelf::append(caselbl)"));
  }
  return out;
}

Shelf Shelf::sample(std::int64_t n) const {
  return sample(n, std::random_device{}(), false);
}

Shelf Shelf::sample(std::int64_t n, std::uint64_t random_state, bool replace) const {
  PLUSS_CHECK(n >= 0, "Shelf::sample: n must be >= 0");
  const auto total = size();
  const auto draw = replace ? n : std::min<std::int64_t>(n, total);
  std::mt19937_64 rng(random_state);
  return take(shelf_sample_indices_(total, draw, replace, rng));
}

Shelf Shelf::sample_fraction_(double frac,
                                std::optional<std::uint64_t> random_state,
                                bool replace) const {
  PLUSS_CHECK(std::isfinite(frac), "Shelf::sample: frac must be finite");
  PLUSS_CHECK(frac >= 0.0, "Shelf::sample: frac must be >= 0");
  PLUSS_CHECK(replace || frac <= 1.0, "Shelf::sample: frac > 1 requires replace = true");
  const auto draw = static_cast<std::int64_t>(
      std::llround(frac * static_cast<double>(size())));
  return sample(draw, random_state.value_or(std::random_device{}()), replace);
}

Shelf Shelf::shuffle(std::optional<std::uint64_t> random_state) const {
  std::vector<std::int64_t> idx(static_cast<std::size_t>(size()));
  std::iota(idx.begin(), idx.end(), std::int64_t{0});
  std::mt19937_64 rng(random_state.value_or(std::random_device{}()));
  std::shuffle(idx.begin(), idx.end(), rng);
  return take(idx);
}

Shelf Shelf::shift(std::int64_t periods) const {
  const auto n = size();
  if (n <= 0 || periods == 0) {
    return *this;
  }

  if (kind() == ShelfKind::Series && !detail::has_labels(*this) && as_series().dim() == 1 &&
      std::abs(periods) < n) {
    // Block form: the kept cells move as one slice and the vacated cells are a block of missing values.
    const auto payload = as_series();
    const auto gap = std::abs(periods);
    const auto keep = n - gap;
    const auto block = [&](const pluss::Series& whole, const pluss::Series& vacated) {
      const auto moved = periods > 0 ? whole.slice(0, 0, keep) : whole.slice(0, gap, n);
      return periods > 0 ? vacated.unite(std::vector<pluss::Series>{moved}, 0) : moved.unite(std::vector<pluss::Series>{vacated}, 0);
    };
    const auto platform = payload.platform();
    const auto values = block(payload, pluss::series::zeros({gap}, payload.scalar_type(), platform));
    const auto source_valid = has_mask() ? *validity_mask() : pluss::series::ones({n}, pluss::codem::ScalarType::Bool, platform);
    const auto valid = block(source_valid, pluss::series::zeros({gap}, pluss::codem::ScalarType::Bool, platform));
    return Shelf(build_impl(Payload(values.contiguous()), std::optional<pluss::Series>(valid.contiguous()), std::nullopt,
                            impl_ref_().display_name_, impl_ref_().label_kind_));
  }

  std::vector<std::int64_t> out_rows(static_cast<std::size_t>(n), 0);
  std::iota(out_rows.begin(), out_rows.end(), static_cast<std::int64_t>(0));

  std::vector<std::int64_t> indices(static_cast<std::size_t>(n), 0);
  std::transform(out_rows.begin(), out_rows.end(), indices.begin(), [&](std::int64_t out_row) {
    const auto src_row = out_row - periods;
    return (src_row >= 0 && src_row < n) ? src_row : static_cast<std::int64_t>(0);
  });

  std::vector<bool> out_valid(static_cast<std::size_t>(n), false);
  std::optional<std::vector<bool>> src_valid = std::nullopt;
  if (has_mask()) {
    src_valid = validity_mask()->host<bool>();
  }

  std::transform(out_rows.begin(), out_rows.end(), out_valid.begin(), [&](std::int64_t out_row) {
    const auto src_row = out_row - periods;
    if (src_row < 0 || src_row >= n) {
      return false;
    }
    return src_valid.has_value() ? (*src_valid)[static_cast<std::size_t>(src_row)] : true;
  });

  auto shifted = take(indices);
  if (std::all_of(out_valid.begin(), out_valid.end(), [](bool v) { return v; })) {
    return shifted.clear_mask();
  }

  auto mask = pluss::series::zeros({n}, pluss::codem::ScalarType::Bool);
  auto* p = reinterpret_cast<bool*>(mask.raw_data());
  std::copy(out_valid.begin(), out_valid.end(), p);
  return shifted.with_mask(mask);
}

Shelf Shelf::slice(std::int64_t start, std::int64_t stop) const {
  const auto [s, e] = normalize_slice(start, stop, size());
  // A contiguous range of a numeric payload is a block copy, not a gather.
  const auto& src = impl_ref_();
  if (const auto* series = std::get_if<pluss::Series>(&src.payload_); series != nullptr && series->dim() == 1) {
    auto payload = series->slice(0, s, e).contiguous();
    std::optional<pluss::Series> mask = std::nullopt;
    if (src.validity_mask_.has_value()) mask = src.validity_mask_->slice(0, s, e).contiguous();
    std::optional<Shelf> labels = std::nullopt;
    if (src.display_labels_.has_value()) labels = src.display_labels_->slice(s, e).label().reset();
    return Shelf(build_impl(Payload(std::move(payload)), std::move(mask), std::move(labels), src.display_name_,
                            src.label_kind_));
  }
  // Text, instants and durations are views too, through their own types: a range of a note shares its text arena, and a range of instants or
  // durations shares the ticks, as a range of numbers does.
  std::optional<Payload> ranged;
  if (const auto* note = std::get_if<pluss::Note>(&src.payload_); note != nullptr && note->dim() == 1) {
    ranged = note->narrow(0, s, e - s);
  } else if (const auto* when = std::get_if<pluss::Timeline>(&src.payload_); when != nullptr && when->dim() == 1) {
    ranged = when->slice(0, s, e);
  } else if (const auto* span = std::get_if<pluss::Duration>(&src.payload_); span != nullptr && span->dim() == 1) {
    ranged = span->slice(0, s, e);
  }
  if (ranged.has_value()) {
    std::optional<pluss::Series> mask = std::nullopt;
    if (src.validity_mask_.has_value()) mask = src.validity_mask_->slice(0, s, e).contiguous();
    std::optional<Shelf> labels = std::nullopt;
    if (src.display_labels_.has_value()) labels = src.display_labels_->slice(s, e).label().reset();
    return Shelf(build_impl(std::move(*ranged), std::move(mask), std::move(labels), src.display_name_, src.label_kind_));
  }
  std::vector<std::int64_t> indices;
  indices.reserve(static_cast<std::size_t>(e - s));
  for (std::int64_t i = s; i < e; ++i) {
    indices.push_back(i);
  }
  return take(indices);
}

namespace {

// The cells at `indices` (negative ones count from the end, every one already checked to lie in range) of a one-dimensional contiguous CPU
// Series, copied where they are. Runs of the output are filled side by side when there are enough cells to pay for it.
pluss::Series gather_cells_(const pluss::Series& source, std::span<const std::int64_t> indices, std::int64_t size) {
  const auto count = static_cast<std::int64_t>(indices.size());
  auto out = pluss::series::empty({count}, source.scalar_type());
  const auto width = static_cast<std::size_t>(source.dtype().itemsize);
  const auto* in = reinterpret_cast<const std::byte*>(source.raw_data());
  auto* dst = reinterpret_cast<std::byte*>(out.raw_data());
  const auto fill = [&](std::int64_t begin, std::int64_t end) {
    const auto copy = [&](auto cell) {
      using Cell = decltype(cell);
      const auto* from = reinterpret_cast<const Cell*>(in);
      auto* to = reinterpret_cast<Cell*>(dst);
      for (std::int64_t i = begin; i < end; ++i) {
        const auto at = indices[static_cast<std::size_t>(i)];
        to[i] = from[at < 0 ? at + size : at];
      }
    };
    switch (width) {
      case 1: copy(std::uint8_t{}); break;
      case 2: copy(std::uint16_t{}); break;
      case 4: copy(std::uint32_t{}); break;
      case 8: copy(std::uint64_t{}); break;
      default:
        for (std::int64_t i = begin; i < end; ++i) {
          const auto at = indices[static_cast<std::size_t>(i)];
          std::memcpy(dst + static_cast<std::size_t>(i) * width, in + static_cast<std::size_t>(at < 0 ? at + size : at) * width, width);
        }
    }
  };
  pluss::mic::for_row_pieces(count, pluss::mic::row_pieces(count, 1), fill);
  return out;
}

}  // namespace

Shelf Shelf::take(std::span<const std::int64_t> indices) const {
  const auto& src = impl_ref_();
  pluss::Series shared_index = pluss::series::undefined();
  bool direct_gather = false;
  Payload out_payload = std::visit([&](const auto& payload) -> Payload {
    using T = std::decay_t<decltype(payload)>;
    if constexpr (std::is_same_v<T, pluss::Series>) {
      // A one-dimensional CPU column: each cell is copied straight from its position, and the validity mask the same way.
      if (payload.is_cpu() && payload.is_contiguous() && payload.dim() == 1) {
        for (const auto raw_idx : indices) {
          if (raw_idx < -src.size_ || raw_idx >= src.size_) {
            normalize_index(raw_idx, src.size_);  // raises the error for a position outside the column
          }
        }
        direct_gather = true;
        return gather_cells_(payload, indices, src.size_);
      }
      std::vector<std::int64_t> idx_norm;
      idx_norm.reserve(indices.size());
      for (const auto raw_idx : indices) {
        idx_norm.push_back(normalize_index(raw_idx, src.size_));
      }
      auto idx_series = int64_index_series(idx_norm);
      shared_index = idx_series;
      if (idx_series.platform() != payload.platform()) {
        idx_series = idx_series.to(payload.platform());
      }
      return payload.take(idx_series);
    } else if constexpr (std::is_same_v<T, pluss::Note>) {
      if (!static_cast<const pluss::coden::NoteBase&>(payload).is_bytes()) {
        // Text cells: the chosen cells are copied once, side by side, into the new note.
        std::vector<std::string_view> chosen;
        chosen.reserve(indices.size());
        std::size_t bytes = 0;
        for (const auto raw_idx : indices) {
          chosen.push_back(payload.at(normalize_index(raw_idx, src.size_)));
          bytes += chosen.back().size();
        }
        std::vector<char> arena;
        arena.reserve(bytes);
        std::vector<std::pair<std::size_t, std::size_t>> spans;
        spans.reserve(chosen.size());
        for (const auto& cell : chosen) {
          spans.emplace_back(arena.size(), cell.size());
          arena.insert(arena.end(), cell.begin(), cell.end());
        }
        return make_utf8_note_packed(std::move(arena), std::move(spans));
      }
      const auto values = note_take_strings(payload, indices, src.size_);
      if (static_cast<const pluss::coden::NoteBase&>(payload).is_bytes()) {
        std::vector<std::string_view> views;
        views.reserve(values.size());
        for (const auto& v : values) views.emplace_back(v);
        const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(views.size())};
        return pluss::coden::ops_internal::note_from_bytes(
            std::span<const std::string_view>(views.data(), views.size()),
            std::span<const std::int64_t>(shape.data(), shape.size()));
      }
      std::vector<std::string_view> views;
      views.reserve(values.size());
      for (const auto& v : values) views.emplace_back(v);
      const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(views.size())};
      return pluss::coden::ops_internal::note_from_utf8(
          std::span<const std::string_view>(views.data(), views.size()),
          std::span<const std::int64_t>(shape.data(), shape.size()));
    } else if constexpr (std::is_same_v<T, pluss::Timeline>) {
      return timeline_take(payload, indices, src.size_);
    } else {
      return duration_take(payload, indices, src.size_);
    }
  }, src.payload_);

  std::optional<pluss::Series> out_mask = std::nullopt;
  if (src.validity_mask_.has_value() && direct_gather && src.validity_mask_->is_cpu() && src.validity_mask_->is_contiguous() &&
      src.validity_mask_->dim() == 1) {
    out_mask = gather_cells_(*src.validity_mask_, indices, src.size_);
  } else if (src.validity_mask_.has_value()) {
    if (shared_index.defined()) {  // the payload already checked and copied the positions
      out_mask = src.validity_mask_->take(shared_index.platform() == src.validity_mask_->platform()
                                              ? shared_index
                                              : shared_index.to(src.validity_mask_->platform()));
    } else {
      std::vector<std::int64_t> idx_norm;
      idx_norm.reserve(indices.size());
      for (const auto raw_idx : indices) {
        idx_norm.push_back(normalize_index(raw_idx, src.size_));
      }
      auto idx_series = int64_index_series(idx_norm);
      if (idx_series.platform() != src.validity_mask_->platform()) {
        idx_series = idx_series.to(src.validity_mask_->platform());
      }
      out_mask = src.validity_mask_->take(idx_series);
    }
  }

  std::optional<Shelf> out_display_labels = std::nullopt;
  if (src.display_labels_.has_value()) {
    out_display_labels = src.display_labels_->take(indices).label().reset();
  }

  return Shelf(build_impl(std::move(out_payload),
                           std::move(out_mask),
                           std::move(out_display_labels),
                           src.display_name_,
                           src.label_kind_));
}

Shelf Shelf::filter(const pluss::Series& bool_mask) const {
  const auto indices = true_indices_from_mask(bool_mask, size());
  return take(indices);
}

Shelf Shelf::filter(const Shelf& bool_mask) const {
  PLUSS_CHECK(bool_mask.kind() == ShelfKind::Series,
              "Shelf::filter: bool mask must be a Bool-typed Series shelf");
  return filter(bool_mask.as_series());
}

Shelf Shelf::dropnull() const {
  if (!has_mask()) {
    return *this;
  }
  const auto indices = detail::true_positions(*validity_mask(), size());
  if (static_cast<std::int64_t>(indices.size()) == size()) {
    return clear_mask();
  }
  auto out = take(indices);
  if (out.has_mask()) {
    return out.clear_mask();
  }
  return out;
}

Shelf Shelf::arrange(bool ascending, bool nulls_last) const {
  if (size() <= 1) {
    return *this;
  }

  if (kind() == ShelfKind::Series && is_numeric_series_type(as_series())) {
    const auto values = as_series();

    if (!has_mask()) {
      const auto order = values.argsort(/*dim=*/0, /*descending=*/!ascending, /*stable=*/true)
                             .host<std::int64_t>();
      return take(order);
    }

    const auto valid = validity_mask()->host<bool>();
    std::vector<std::int64_t> valid_idx;
    std::vector<std::int64_t> null_idx;
    valid_idx.reserve(static_cast<std::size_t>(size()));
    null_idx.reserve(static_cast<std::size_t>(size()));
    for (std::int64_t i = 0; i < size(); ++i) {
      if (valid[static_cast<std::size_t>(i)]) {
        valid_idx.push_back(i);
      } else {
        null_idx.push_back(i);
      }
    }

    std::vector<std::int64_t> sorted_valid_global_idx;
    sorted_valid_global_idx.reserve(valid_idx.size());
    if (!valid_idx.empty()) {
      const auto valid_order_local = values.take(int64_index_series(valid_idx))
                                         .argsort(/*dim=*/0, /*descending=*/!ascending, /*stable=*/true)
                                         .host<std::int64_t>();
      for (const auto local_idx : valid_order_local) {
        sorted_valid_global_idx.push_back(valid_idx[static_cast<std::size_t>(local_idx)]);
      }
    }

    std::vector<std::int64_t> order;
    order.reserve(static_cast<std::size_t>(size()));
    if (nulls_last) {
      order.insert(order.end(), sorted_valid_global_idx.begin(), sorted_valid_global_idx.end());
      order.insert(order.end(), null_idx.begin(), null_idx.end());
    } else {
      order.insert(order.end(), null_idx.begin(), null_idx.end());
      order.insert(order.end(), sorted_valid_global_idx.begin(), sorted_valid_global_idx.end());
    }

    return take(order);
  }

  if (kind() == ShelfKind::Timeline) {
    const auto ticks = as_timeline().ticks();
    std::optional<std::vector<bool>> valid = std::nullopt;
    if (has_mask()) {
      valid = validity_mask()->host<bool>();
    }

    std::vector<std::int64_t> indices(static_cast<std::size_t>(size()));
    std::iota(indices.begin(), indices.end(), static_cast<std::int64_t>(0));

    std::stable_sort(indices.begin(), indices.end(), [&](std::int64_t lhs, std::int64_t rhs) {
      if (valid.has_value()) {
        const bool lv = (*valid)[static_cast<std::size_t>(lhs)];
        const bool rv = (*valid)[static_cast<std::size_t>(rhs)];
        if (lv != rv) {
          return nulls_last ? lv : !lv;
        }
      }

      const auto lt = ticks[static_cast<std::size_t>(lhs)];
      const auto rt = ticks[static_cast<std::size_t>(rhs)];
      if (lt == rt) {
        return false;
      }
      return ascending ? (lt < rt) : (lt > rt);
    });

    return take(indices);
  }

  if (kind() == ShelfKind::Note || (kind() == ShelfKind::Series && !is_numeric_series_type(as_series()))) {
    std::vector<std::string> keys;
    keys.reserve(static_cast<std::size_t>(size()));
    if (kind() == ShelfKind::Note) {
      const auto& note = as_note();
      for (std::int64_t i = 0; i < size(); ++i) {
        keys.emplace_back(note.at(i));
      }
    } else {
      for (std::int64_t i = 0; i < size(); ++i) {
        keys.emplace_back(shelf_scalar_string_at(*this, i));
      }
    }

    std::optional<std::vector<bool>> valid = std::nullopt;
    if (has_mask()) {
      valid = validity_mask()->host<bool>();
    }

    std::vector<std::int64_t> indices(static_cast<std::size_t>(size()));
    std::iota(indices.begin(), indices.end(), static_cast<std::int64_t>(0));

    std::stable_sort(indices.begin(), indices.end(), [&](std::int64_t lhs, std::int64_t rhs) {
      if (valid.has_value()) {
        const bool lv = (*valid)[static_cast<std::size_t>(lhs)];
        const bool rv = (*valid)[static_cast<std::size_t>(rhs)];
        if (lv != rv) {
          return nulls_last ? lv : !lv;
        }
      }

      const auto& lk = keys[static_cast<std::size_t>(lhs)];
      const auto& rk = keys[static_cast<std::size_t>(rhs)];
      if (lk == rk) {
        return false;
      }
      return ascending ? (lk < rk) : (lk > rk);
    });

    return take(indices);
  }

  std::vector<std::int64_t> indices(static_cast<std::size_t>(size()));
  std::iota(indices.begin(), indices.end(), static_cast<std::int64_t>(0));

  std::stable_sort(indices.begin(), indices.end(), [&](std::int64_t lhs, std::int64_t rhs) {
    const auto lhs_valid = is_valid(lhs);
    const auto rhs_valid = is_valid(rhs);
    if (lhs_valid != rhs_valid) {
      if (nulls_last) {
        return lhs_valid;
      }
      return !lhs_valid;
    }

    const auto cmp = compare_rows(lhs, rhs, nulls_last);
    if (cmp == 0) {
      return false;
    }
    return ascending ? (cmp < 0) : (cmp > 0);
  });

  return take(indices);
}

ShelfSortBuilder Shelf::sort(bool ascending, bool nulls_last) const {
  return ShelfSortBuilder(*this, ascending, nulls_last);
}

ShelfSortBuilder::ShelfSortBuilder(Shelf base, bool ascending, bool nulls_last)
    : base_(std::move(base)), ascending_(ascending), nulls_last_(nulls_last) {}

Shelf ShelfSortBuilder::asc() const {
  return base_.arrange(true, nulls_last_);
}

Shelf ShelfSortBuilder::desc() const {
  return base_.arrange(false, nulls_last_);
}

Shelf ShelfSortBuilder::done() const {
  return base_.arrange(ascending_, nulls_last_);
}

ShelfSortBuilder::operator Shelf() const {
  return done();
}

Shelf Shelf::ffill(std::int64_t limit) const {
  return forward_fill_shelf(*this, limit);
}

Shelf Shelf::bfill(std::int64_t limit) const {
  return backward_fill_shelf(*this, limit);
}

Shelf Shelf::interp(std::int64_t limit) const {
  PLUSS_CHECK(limit == -1 || limit >= 0, "Shelf::interp: limit must be -1 or >= 0");
  PLUSS_CHECK(kind() == ShelfKind::Series && is_numeric_series_type(as_series()),
              "Shelf::interp is only valid for numeric Series payload");
  if (limit == 0 || size() == 0) {
    return *this;
  }
  auto valid = notnull().as_series().host<bool>();
  if (all_true(valid)) {
    return *this;
  }

  const auto source = as_series().to(pluss::codem::ScalarType::Float64);
  const auto platform = as_series().platform();
  const auto values = source.host<double>();
  std::vector<double> out = values;

  std::int64_t left = -1;
  for (std::int64_t i = 0; i < size(); ++i) {
    if (valid[static_cast<std::size_t>(i)]) {
      if (left >= 0 && i - left > 1) {
        const auto gap = i - left - 1;
        const auto fill_count = limit < 0 ? gap : std::min<std::int64_t>(gap, limit);
        const auto left_value = values[static_cast<std::size_t>(left)];
        const auto right_value = values[static_cast<std::size_t>(i)];
        for (std::int64_t k = 1; k <= fill_count; ++k) {
          const auto pos = left + k;
          const auto weight = static_cast<double>(k) / static_cast<double>(gap + 1);
          out[static_cast<std::size_t>(pos)] =
              left_value + (right_value - left_value) * weight;
          valid[static_cast<std::size_t>(pos)] = true;
        }
      }
      left = i;
    }
  }

  auto series = pluss::series::empty(
      {size()}, pluss::codem::ScalarType::Float64, platform);
  if (!out.empty()) {
    auto cpu = pluss::series::empty({size()}, pluss::codem::ScalarType::Float64);
    std::memcpy(cpu.raw_data(), out.data(), out.size() * sizeof(double));
    series = platform == pluss::codem::Platform::CPU ? cpu : cpu.to(platform);
  }
  if (all_true(valid)) {
    return Shelf(series);
  }
  auto mask = bool_series_from_bools(valid);
  if (mask.platform() != platform) {
    mask = mask.to(platform);
  }
  return Shelf(series, mask);
}

namespace {

template <class T>
bool bucketize_pass_(const T* x, const bool* ok, std::int64_t n, const std::vector<double>& edges, const std::vector<std::int64_t>& labels, bool right,
                     bool include_lowest, std::int64_t* out, bool* assigned) {
  const auto edge_count = static_cast<std::int64_t>(edges.size());
  std::int64_t unassigned = 0;
  std::int64_t pieces = pluss::mic::row_pieces(n, 1);
  std::vector<std::int64_t> missed(static_cast<std::size_t>(std::max<std::int64_t>(pieces, 1)), 0);
  const auto per = (n + std::max<std::int64_t>(pieces, 1) - 1) / std::max<std::int64_t>(pieces, 1);
  const auto work = [&](std::int64_t piece) {
    const auto begin = piece * per;
    const auto end = std::min(n, begin + per);
    std::int64_t miss = 0;
    for (std::int64_t i = begin; i < end; ++i) {
      const double v = static_cast<double>(x[i]);
      std::int64_t bin = -1;
      if ((ok == nullptr || ok[i]) && !std::isnan(v)) {
        if (right) {
          const auto k = static_cast<std::int64_t>(std::lower_bound(edges.begin(), edges.end(), v) - edges.begin());  // first edge >= v
          if (k == 0) {
            bin = (include_lowest && v == edges[0]) ? 0 : -1;
          } else if (k < edge_count) {
            bin = k - 1;
          }
        } else {
          const auto k = static_cast<std::int64_t>(std::upper_bound(edges.begin(), edges.end(), v) - edges.begin());  // first edge > v
          if (k >= 1 && k < edge_count) bin = k - 1;
        }
      }
      assigned[i] = bin >= 0;
      out[i] = labels[static_cast<std::size_t>(bin >= 0 ? bin : 0)];
      miss += bin < 0 ? 1 : 0;
    }
    missed[static_cast<std::size_t>(piece)] = miss;
  };
  if (pieces <= 1) {
    pieces = 1;
    work(0);
  } else {
    pluss::tils::parfor(pieces, work);
  }
  for (const auto m : missed) unassigned += m;
  return unassigned == 0;
}

bool bucketized_cells_(const Shelf& column, const std::vector<double>& edges, const std::vector<std::int64_t>& labels, bool right, bool include_lowest,
                       Shelf& result) {
  if (column.kind() != ShelfKind::Series) return false;
  const auto& series = column.as_series();
  if (!series.is_cpu() || !series.is_contiguous() || series.dim() != 1) return false;
  const bool* ok = nullptr;
  if (detail::has_mask(column)) {
    const auto& mask = *detail::validity_mask(column);
    if (!mask.is_cpu() || mask.scalar_type() != pluss::codem::ScalarType::Bool || !mask.is_contiguous()) return false;
    ok = reinterpret_cast<const bool*>(mask.raw_data());
  }
  const auto n = series.numel();
  auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Int64);
  auto flags = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
  auto* o = reinterpret_cast<std::int64_t*>(out.raw_data());
  auto* a = reinterpret_cast<bool*>(flags.raw_data());
  bool all = false;
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64:
      all = bucketize_pass_(reinterpret_cast<const double*>(series.raw_data()), ok, n, edges, labels, right, include_lowest, o, a);
      break;
    case pluss::codem::ScalarType::Float32:
      all = bucketize_pass_(reinterpret_cast<const float*>(series.raw_data()), ok, n, edges, labels, right, include_lowest, o, a);
      break;
    case pluss::codem::ScalarType::Int64:
      all = bucketize_pass_(reinterpret_cast<const std::int64_t*>(series.raw_data()), ok, n, edges, labels, right, include_lowest, o, a);
      break;
    case pluss::codem::ScalarType::Int32:
      all = bucketize_pass_(reinterpret_cast<const std::int32_t*>(series.raw_data()), ok, n, edges, labels, right, include_lowest, o, a);
      break;
    default:
      return false;
  }
  result = all ? Shelf(out) : Shelf(out, flags);
  return true;
}

}  // namespace

Shelf Shelf::bucketize(pluss::msharp::RangeView::Double bins,
                         pluss::msharp::RangeView::Int labels,
                         bool right,
                         bool include_lowest) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::bucketize is only valid for Series payload");
  PLUSS_CHECK(is_numeric_series_type(as_series()),
              "Shelf::bucketize is only valid for numeric Series payload");

  std::vector<double> edges(bins.begin(), bins.end());
  PLUSS_CHECK(edges.size() >= 2, "Shelf::bucketize: bins must contain at least two edges");
  for (std::size_t i = 0; i < edges.size(); ++i) {
    PLUSS_CHECK(!std::isnan(edges[i]),
                "Shelf::bucketize: bin edges must not be NaN");
    if (i > 0) {
      PLUSS_CHECK(edges[i] > edges[i - 1],
                  "Shelf::bucketize: bin edges must be strictly increasing");
    }
  }

  const auto bucket_count = static_cast<std::int64_t>(edges.size() - 1);
  std::vector<std::int64_t> label_values;
  if (labels.size() == 0) {
    label_values.resize(static_cast<std::size_t>(bucket_count));
    std::iota(label_values.begin(), label_values.end(), static_cast<std::int64_t>(0));
  } else {
    PLUSS_CHECK(static_cast<std::int64_t>(labels.size()) == bucket_count,
                "Shelf::bucketize: labels size must equal bins.size() - 1");
    label_values.assign(labels.begin(), labels.end());
  }

  // A plain number column on the CPU: each value finds its bin by a search over the edges in one pass (side by side when there are many values),
  // instead of a comparison of the whole column for every bin. A value outside every bin, a NaN, and a missing cell have no bin.
  if (Shelf fast; bucketized_cells_(*this, edges, label_values, right, include_lowest, fast)) {
    return fast;
  }

  auto x = as_series().to(pluss::codem::ScalarType::Float64);
  const auto platform = x.platform();
  auto out = pluss::series::full({x.numel()},
                                 static_cast<double>(label_values.front()),
                                 pluss::codem::ScalarType::Int64).to(platform);
  auto assigned = pluss::series::zeros({x.numel()}, pluss::codem::ScalarType::Bool).to(platform);

  pluss::Series base_valid = pluss::series::undefined();
  if (has_mask()) {
    base_valid = notnull().as_series();
    if (base_valid.platform() != platform) {
      base_valid = base_valid.to(platform);
    }
  } else {
    base_valid = pluss::series::ones({x.numel()}, pluss::codem::ScalarType::Bool).to(platform);
  }

  for (std::int64_t i = 0; i < bucket_count; ++i) {
    const double left = edges[static_cast<std::size_t>(i)];
    const double right_edge = edges[static_cast<std::size_t>(i + 1)];

    pluss::Series lower = pluss::series::undefined();
    if (right) {
      lower = (i == 0 && include_lowest) ? x.ge(left) : x.gt(left);
    } else {
      lower = x.ge(left);
    }
    const auto upper = right ? x.le(right_edge) : x.lt(right_edge);
    auto mask = lower.logical_and(upper).logical_and(base_valid);

    out = pluss::series::where(mask, static_cast<double>(label_values[static_cast<std::size_t>(i)]), out);
    assigned = assigned.logical_or(mask);
  }

  const auto assigned_count = assigned.count().to(pluss::codem::Platform::CPU).host<std::int64_t>().front();
  if (assigned_count == x.numel()) {
    return Shelf(out);
  }
  return Shelf(out, assigned);
}

Shelf Shelf::distinct(bool dropnull) const {
  if (const auto groups = cell_groups(*this)) {
    // The first row of each group, in the order the groups first appear; the group of missing cells only when asked for.
    std::vector<std::int64_t> first;
    first.reserve(groups->first_rows.size());
    for (std::size_t g = 0; g < groups->first_rows.size(); ++g) {
      if (dropnull && static_cast<std::int64_t>(g) == groups->null_group) continue;
      first.push_back(groups->first_rows[g]);
    }
    return take(first);
  }
  std::vector<std::int64_t> keep_indices;
  keep_indices.reserve(static_cast<std::size_t>(size()));

  std::unordered_set<std::string> seen;
  seen.reserve(static_cast<std::size_t>(size()));
  bool null_emitted = false;

  std::optional<std::vector<bool>> valid;
  if (has_mask()) {
    valid = validity_mask()->host<bool>();
  }

  for (std::int64_t i = 0; i < size(); ++i) {
    const bool is_valid = !valid.has_value() || (*valid)[static_cast<std::size_t>(i)];
    if (!is_valid) {
      if (!dropnull && !null_emitted) {
        keep_indices.push_back(i);
        null_emitted = true;
      }
      continue;
    }

    const auto key = shelf_key_at(*this, i);
    if (seen.insert(key).second) {
      keep_indices.push_back(i);
    }
  }

  return take(keep_indices);
}

Shelf Shelf::freq() const {
  return freq(ShelfFreqOptions{});
}

Shelf Shelf::freq(ShelfFreqOptions options) const {
  PLUSS_CHECK(options.top >= 0, "Shelf::freq: top must be >= 0");

  struct FreqRow {
    std::string key;
    std::int64_t count{0};
  };

  std::vector<FreqRow> rows;
  std::unordered_map<std::string, std::size_t> index_by_key;
  bool grouped_and_ordered = false;

  if (const auto groups = cell_groups(*this)) {
    std::vector<std::int64_t> count(groups->first_rows.size(), 0);
    for (const auto code : groups->code) ++count[static_cast<std::size_t>(code)];
    // Order the (count, group) pairs first, which are two numbers each, and write the text of the labels that are kept only.
    std::vector<std::pair<std::int64_t, std::size_t>> counted;
    counted.reserve(count.size());
    for (std::size_t g = 0; g < count.size(); ++g) {
      if (static_cast<std::int64_t>(g) == groups->null_group && options.dropnull) continue;
      counted.emplace_back(count[g], g);
    }
    if (options.sort) {
      std::stable_sort(counted.begin(), counted.end(), [&options](const auto& lhs, const auto& rhs) {
        return options.ascending ? lhs.first < rhs.first : lhs.first > rhs.first;
      });
    }
    if (options.top > 0 && static_cast<std::size_t>(options.top) < counted.size()) {
      counted.resize(static_cast<std::size_t>(options.top));
    }
    rows.reserve(counted.size());
    for (const auto& [n, g] : counted) {
      const bool is_null = static_cast<std::int64_t>(g) == groups->null_group;
      rows.push_back(FreqRow{is_null ? std::string("NULL") : shelf_key_at(*this, groups->first_rows[g]), n});
    }
    grouped_and_ordered = true;
  } else {
  std::optional<std::vector<bool>> valid;
  if (has_mask()) {
    valid = validity_mask()->host<bool>();
  }

  for (std::int64_t i = 0; i < size(); ++i) {
    const bool is_valid = !valid.has_value() || (*valid)[static_cast<std::size_t>(i)];
    if (!is_valid && options.dropnull) {
      continue;
    }
    const std::string key = is_valid ? shelf_key_at(*this, i) : "NULL";
    const auto [it, inserted] = index_by_key.emplace(key, rows.size());
    if (inserted) {
      rows.push_back(FreqRow{key, 1});
    } else {
      rows[it->second].count += 1;
    }
  }
  }

  if (options.sort && !grouped_and_ordered) {
    std::stable_sort(rows.begin(), rows.end(), [&options](const FreqRow& lhs, const FreqRow& rhs) {
      if (lhs.count == rhs.count) {
        return false;
      }
      return options.ascending ? (lhs.count < rhs.count) : (lhs.count > rhs.count);
    });
  }
  if (!grouped_and_ordered && options.top > 0 && static_cast<std::size_t>(options.top) < rows.size()) {
    rows.resize(static_cast<std::size_t>(options.top));
  }

  std::vector<std::string> labels;
  labels.reserve(rows.size());
  std::vector<std::int64_t> counts;
  counts.reserve(rows.size());
  for (const auto& row : rows) {
    labels.push_back(row.key);
    counts.push_back(row.count);
  }

  auto label_shelf = Shelf(make_utf8_note(labels));
  auto count_series = pluss::series::empty({static_cast<std::int64_t>(counts.size())},
                                           pluss::codem::ScalarType::Int64);
  if (!counts.empty()) {
    std::memcpy(count_series.raw_data(), counts.data(), counts.size() * sizeof(std::int64_t));
  }
  auto count_shelf = Shelf(count_series).label().set(label_shelf);
  if (options.kind == ShelfFreqKind::Prop) {
    if (count_shelf.size() == 0) {
      return Shelf(pluss::series::empty({0}, pluss::codem::ScalarType::Float64))
          .label().set(label_shelf)
          .name("prop");
    }
    const auto total =
        static_cast<double>(count_shelf.sum().shelf().as_series().host<std::int64_t>().front());
    return count_shelf.div(total).label().set(label_shelf).name("prop");
  }
  return count_shelf.name("count");
}

Shelf detail::freq_count_shelf(const Shelf& shelf,
                                 std::int64_t top_n,
                                 bool dropnull,
                                 std::string_view display_name) {
  auto out = shelf.freq(ShelfFreqOptions{.dropnull = dropnull, .top = top_n});
  if (!display_name.empty()) {
    out = out.name(std::string(display_name));
  }
  return out;
}

ShelfValue Shelf::ndistinct(bool dropnull) const {
  auto value = pluss::series::empty({1}, pluss::codem::ScalarType::Int64);
  if (const auto groups = cell_groups(*this)) {
    reinterpret_cast<std::int64_t*>(value.raw_data())[0] =
        static_cast<std::int64_t>(groups->first_rows.size()) - ((dropnull && groups->null_group >= 0) ? 1 : 0);
    return ShelfValue(Shelf(value));
  }
  reinterpret_cast<std::int64_t*>(value.raw_data())[0] = distinct(dropnull).size();
  return ShelfValue(Shelf(value));
}

Shelf Shelf::duplicated(bool keep_first, bool keep_last) const {
  PLUSS_CHECK(!(keep_first && keep_last),
              "Shelf::duplicated: keep_first and keep_last cannot both be true");
  if (const auto groups = cell_groups(*this)) {
    std::vector<std::int64_t> count(groups->first_rows.size(), 0);
    for (const auto code : groups->code) ++count[static_cast<std::size_t>(code)];
    auto out = pluss::series::empty({size()}, pluss::codem::ScalarType::Bool);
    auto* flag = reinterpret_cast<bool*>(out.raw_data());
    std::vector<std::int64_t> seen(count.size(), 0);
    for (std::int64_t row = 0; row < size(); ++row) {
      const auto g = static_cast<std::size_t>(groups->code[static_cast<std::size_t>(row)]);
      const auto at = seen[g]++;
      flag[row] = count[g] > 1 && at >= (keep_first ? 1 : 0) && at < count[g] - (keep_last ? 1 : 0);
    }
    return Shelf(out);
  }
  std::vector<bool> duplicated_mask(static_cast<std::size_t>(size()), false);
  std::optional<std::vector<bool>> valid;
  if (has_mask()) {
    valid = validity_mask()->host<bool>();
  }

  std::unordered_map<std::string, std::vector<std::int64_t>> rows_by_key;
  rows_by_key.reserve(static_cast<std::size_t>(size()));
  for (std::int64_t row = 0; row < size(); ++row) {
    const bool observed = !valid.has_value() || (*valid)[static_cast<std::size_t>(row)];
    const auto key = observed ? shelf_key_at(*this, row) : std::string{"NULL"};
    rows_by_key[key].push_back(row);
  }

  for (const auto& [_, rows] : rows_by_key) {
    if (rows.size() <= 1) {
      continue;
    }
    const std::size_t start = keep_first ? 1 : 0;
    const std::size_t stop = keep_last ? rows.size() - 1 : rows.size();
    for (std::size_t i = start; i < stop; ++i) {
      duplicated_mask[static_cast<std::size_t>(rows[i])] = true;
    }
  }
  return Shelf(bool_series_from_bools(duplicated_mask));
}

Shelf Shelf::repeated() const {
  if (const auto groups = cell_groups(*this)) {
    std::vector<std::int64_t> count(groups->first_rows.size(), 0);
    for (const auto code : groups->code) ++count[static_cast<std::size_t>(code)];
    auto out = pluss::series::empty({size()}, pluss::codem::ScalarType::Bool);
    auto* flag = reinterpret_cast<bool*>(out.raw_data());
    for (std::int64_t row = 0; row < size(); ++row) {
      flag[row] = count[static_cast<std::size_t>(groups->code[static_cast<std::size_t>(row)])] > 1;
    }
    return Shelf(out);
  }
  std::vector<bool> repeated_mask(static_cast<std::size_t>(size()), false);
  std::optional<std::vector<bool>> valid;
  if (has_mask()) {
    valid = validity_mask()->host<bool>();
  }

  std::unordered_map<std::string, std::vector<std::int64_t>> rows_by_key;
  rows_by_key.reserve(static_cast<std::size_t>(size()));
  for (std::int64_t row = 0; row < size(); ++row) {
    const bool observed = !valid.has_value() || (*valid)[static_cast<std::size_t>(row)];
    const auto key = observed ? shelf_key_at(*this, row) : std::string{"NULL"};
    rows_by_key[key].push_back(row);
  }

  for (const auto& [_, rows] : rows_by_key) {
    if (rows.size() <= 1) {
      continue;
    }
    for (const auto row : rows) {
      repeated_mask[static_cast<std::size_t>(row)] = true;
    }
  }
  return Shelf(bool_series_from_bools(repeated_mask));
}

ShelfView Shelf::describe(bool render) const {
  const auto name = named() ? this->name() : std::string("value");

  if (kind() == ShelfKind::Series && is_numeric_series_type(as_series())) {
    auto desc_frame = DataFrame({{name, *this}}).describe(false);
    auto out = desc_frame.features(name);
    return ShelfView(std::move(out), render, "describe");
  }

  if (kind() == ShelfKind::Note) {
    const auto non_null = count(true).as_series().host<std::int64_t>().front();
    const auto distinct_count = distinct(/*dropnull=*/true).count(true).as_series().host<std::int64_t>().front();
    auto counts = freq();

    std::string top_value = "NULL";
    std::int64_t top_freq = 0;
    if (counts.size() > 0) {
      top_value = shelf_scalar_string_at(counts.label().values(), 0);
      top_freq = counts.as_series().host<std::int64_t>().front();
    }

    std::vector<std::string> summary_values{
        std::to_string(non_null),
        std::to_string(distinct_count),
        top_value,
        std::to_string(top_freq),
    };

    std::vector<std::string_view> summary_views;
    summary_views.reserve(summary_values.size());
    for (const auto& v : summary_values) {
      summary_views.emplace_back(v);
    }
    const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(summary_views.size())};
    auto payload = pluss::coden::ops_internal::note_from_utf8(
        std::span<const std::string_view>(summary_views.data(), summary_views.size()),
        std::span<const std::int64_t>(shape.data(), shape.size()));

    auto out = Shelf(payload)
                   .label().set(Shelf(make_utf8_note({"count", "unique", "top", "freq"})))
                   .name(name);
    return ShelfView(std::move(out), render, "describe");
  }

  PLUSS_FAIL("Shelf::describe supports numeric Series and Note payloads");
}

ShelfValue Shelf::sum() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::sum is only valid for Series payload");
  auto s = as_series();
  if (has_mask()) {
    s = s.masked_select(notnull().as_series());
  }
  PLUSS_CHECK(s.numel() > 0, "Shelf::sum on an empty (all-null) selection");
  return ShelfValue(Shelf(s.sum().reshape({1})));
}

ShelfValue Shelf::prod() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::prod is only valid for Series payload");
  auto s = as_series();
  if (has_mask()) {
    s = s.masked_select(notnull().as_series());
  }
  PLUSS_CHECK(s.numel() > 0, "Shelf::prod on an empty (all-null) selection");
  return ShelfValue(Shelf(s.prod().reshape({1})));
}

ShelfValue Shelf::count(bool count_true) const {
  if (kind() == ShelfKind::Series) {
    auto s = as_series();
    PLUSS_CHECK(count_true || s.scalar_type() == pluss::codem::ScalarType::Bool,
                "Shelf::count(false) is only valid for Bool Series payload");
    // On the CPU the cells are counted where they are, with no copy of the observed cells first: a non-Bool column counts its observed cells,
    // a Bool column the observed cells equal to count_true.
    if (s.is_cpu() && s.is_contiguous() && s.dim() == 1 && (!has_mask() || (validity_mask()->is_cpu() && validity_mask()->is_contiguous()))) {
      pluss::Series valid = has_mask() ? validity_mask()->contiguous() : pluss::series::undefined();
      const bool* ok = has_mask() ? reinterpret_cast<const bool*>(valid.raw_data()) : nullptr;
      const auto n = s.numel();
      std::int64_t total = 0;
      if (s.scalar_type() == pluss::codem::ScalarType::Bool) {
        const auto* cells = reinterpret_cast<const bool*>(s.raw_data());
        if (ok == nullptr) {
          total = static_cast<std::int64_t>(std::count(cells, cells + n, count_true));
        } else {
          for (std::int64_t i = 0; i < n; ++i) total += static_cast<std::int64_t>((cells[i] == count_true) & ok[i]);
        }
      } else {
        total = *detail::observed_count_of(*this);
      }
      auto out = pluss::series::empty({1}, pluss::codem::ScalarType::Int64);
      reinterpret_cast<std::int64_t*>(out.raw_data())[0] = total;
      return ShelfValue(Shelf(out));
    }
    if (has_mask()) {
      s = s.masked_select(notnull().as_series());
    }
    return ShelfValue(Shelf(s.count(count_true).reshape({1})));
  }

  PLUSS_CHECK(count_true, "Shelf::count(false) is only valid for Bool Series payload");
  std::int64_t total = size();
  if (has_mask()) {
    const auto valid = notnull().as_series().host<bool>();
    total = static_cast<std::int64_t>(std::count(valid.begin(), valid.end(), true));
  }
  auto out = pluss::series::empty({1}, pluss::codem::ScalarType::Int64);
  reinterpret_cast<std::int64_t*>(out.raw_data())[0] = total;
  return ShelfValue(Shelf(out));
}

ShelfValue Shelf::any(bool skipnull) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::any is only valid for Series payload");
  auto s = as_series();
  PLUSS_CHECK(s.scalar_type() == pluss::codem::ScalarType::Bool,
              "Shelf::any is only valid for Bool Series payload");

  if (has_mask()) {
    PLUSS_CHECK(skipnull,
                "Shelf::any(skipnull=false) is not supported for nullable Bool Series payload");
    const auto valid = notnull().as_series();
    s = s.logical_and(valid);
  }

  if (s.is_cpu() && s.is_contiguous()) {  // stops at the first true cell
    const auto* flags = reinterpret_cast<const bool*>(s.raw_data());
    return ShelfValue(Shelf(bool_series_from_bools({std::find(flags, flags + s.numel(), true) != flags + s.numel()})));
  }
  const auto true_count = s.count(true).host<std::int64_t>().front();
  return ShelfValue(Shelf(bool_series_from_bools({true_count > 0})));
}

ShelfValue Shelf::all(bool skipnull) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::all is only valid for Series payload");
  auto s = as_series();
  PLUSS_CHECK(s.scalar_type() == pluss::codem::ScalarType::Bool,
              "Shelf::all is only valid for Bool Series payload");

  if (has_mask()) {
    PLUSS_CHECK(skipnull,
                "Shelf::all(skipnull=false) is not supported for nullable Bool Series payload");
    const auto valid = notnull().as_series();
    s = s.logical_or(valid.logical_not());
  }

  if (s.is_cpu() && s.is_contiguous()) {  // stops at the first false cell
    const auto* flags = reinterpret_cast<const bool*>(s.raw_data());
    return ShelfValue(Shelf(bool_series_from_bools({std::find(flags, flags + s.numel(), false) == flags + s.numel()})));
  }
  const auto true_count = s.count(true).host<std::int64_t>().front();
  return ShelfValue(Shelf(bool_series_from_bools({true_count == s.numel()})));
}

ShelfValue Shelf::mean() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::mean is only valid for Series payload");
  auto s = as_series();
  if (has_mask()) {
    s = s.masked_select(notnull().as_series());
  }
  if (is_numeric_series_type(s)) {
    s = s.to(
        s.platform() == pluss::codem::Platform::CPU
            ? pluss::codem::ScalarType::Float64
            : pluss::codem::ScalarType::Float32);
  }
  PLUSS_CHECK(s.numel() > 0, "Shelf::mean on an empty (all-null) selection");
  return ShelfValue(Shelf(s.mean().reshape({1})));
}

// The smallest or largest observed cell of a numeric column on the CPU, read where the cells are: no copy of the observed cells. A NaN
// cell makes the answer NaN. Nothing when the column is of another kind, is not contiguous, or has no observed cell.
std::optional<pluss::Series> observed_extreme_in_place(const Shelf& shelf, bool want_min) {
  if (shelf.kind() != ShelfKind::Series || !detail::has_mask(shelf)) return std::nullopt;
  const auto series = shelf.as_series();
  if (!series.is_cpu() || !series.is_contiguous()) return std::nullopt;
  const auto valid = detail::validity_mask(shelf)->contiguous();
  if (!valid.is_cpu()) return std::nullopt;
  const auto* ok = reinterpret_cast<const bool*>(valid.raw_data());
  const auto n = series.numel();
  const auto scan = [&](auto sample) -> std::optional<pluss::Series> {
    using T = decltype(sample);
    const auto* v = reinterpret_cast<const T*>(series.raw_data());
    bool found = false;
    T best{};
    for (std::int64_t i = 0; i < n; ++i) {
      if (!ok[i]) continue;
      const T x = v[i];
      if (!found) {
        best = x;
        found = true;
      } else if constexpr (std::is_floating_point_v<T>) {
        if (best == best && (x != x || (want_min ? x < best : x > best))) best = x;
      } else if (want_min ? x < best : x > best) {
        best = x;
      }
    }
    if (!found) return std::nullopt;
    auto out = pluss::series::empty({1}, series.scalar_type());
    *reinterpret_cast<T*>(out.raw_data()) = best;
    return out;
  };
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64: return scan(double{});
    case pluss::codem::ScalarType::Float32: return scan(float{});
    case pluss::codem::ScalarType::Int64: return scan(std::int64_t{});
    case pluss::codem::ScalarType::Int32: return scan(std::int32_t{});
    default: return std::nullopt;
  }
}

// The median of the observed cells of a numeric column on the CPU: two selections instead of a sort of a copy. Nothing when the
// column is of another kind, is not contiguous, has no observed cell, or holds a NaN (the general path answers those).
std::optional<pluss::Series> observed_median_in_place(const Shelf& shelf) {
  if (shelf.kind() != ShelfKind::Series) return std::nullopt;
  const auto series = shelf.as_series();
  if (!series.is_cpu() || !series.is_contiguous()) return std::nullopt;
  const bool* ok = nullptr;
  pluss::Series valid = pluss::series::undefined();
  if (detail::has_mask(shelf)) {
    valid = detail::validity_mask(shelf)->contiguous();
    if (!valid.is_cpu()) return std::nullopt;
    ok = reinterpret_cast<const bool*>(valid.raw_data());
  }
  const auto n = series.numel();
  std::vector<double> kept;
  kept.reserve(static_cast<std::size_t>(n));
  const auto gather = [&](auto sample) {
    using T = decltype(sample);
    const auto* v = reinterpret_cast<const T*>(series.raw_data());
    for (std::int64_t i = 0; i < n; ++i) {
      if (ok != nullptr && !ok[i]) continue;
      const auto x = static_cast<double>(v[i]);
      if (x != x) return false;
      kept.push_back(x);
    }
    return true;
  };
  bool clean = false;
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64: clean = gather(double{}); break;
    case pluss::codem::ScalarType::Float32: clean = gather(float{}); break;
    case pluss::codem::ScalarType::Int64: clean = gather(std::int64_t{}); break;
    case pluss::codem::ScalarType::Int32: clean = gather(std::int32_t{}); break;
    default: return std::nullopt;
  }
  if (!clean || kept.empty()) return std::nullopt;
  const auto count = static_cast<std::int64_t>(kept.size());
  const auto upper = static_cast<std::size_t>(count / 2);
  std::nth_element(kept.begin(), kept.begin() + static_cast<std::ptrdiff_t>(upper), kept.end());
  double median = kept[upper];
  if (count % 2 == 0) {
    const double lower = *std::max_element(kept.begin(), kept.begin() + static_cast<std::ptrdiff_t>(upper));
    median = lower + (median - lower) * 0.5;
  }
  auto out = pluss::series::empty({1}, pluss::codem::ScalarType::Float64);
  *reinterpret_cast<double*>(out.raw_data()) = median;
  return out;
}

// The median of the distances from the median: a spread that one extreme value cannot move.
ShelfValue Shelf::mad() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::mad is only valid for Series payload");
  return sub(median().to_dbl()).abs().median();
}

ShelfValue Shelf::median() const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::median is only valid for Series payload");
  if (const auto fast = observed_median_in_place(*this)) {
    return ShelfValue(Shelf(*fast));
  }
  auto s = as_series();
  if (has_mask()) {
    s = s.masked_select(notnull().as_series());
  }
  if (is_numeric_series_type(s)) {
    s = s.to(
        s.platform() == pluss::codem::Platform::CPU
            ? pluss::codem::ScalarType::Float64
            : pluss::codem::ScalarType::Float32);
  }
  PLUSS_CHECK(s.numel() > 0, "Shelf::median on an empty (all-null) selection");
  // Interpolated median (the average of the two middle values for an even count), as describe() and percentiles() report it.
  return ShelfValue(Shelf(s.quantile(0.5).reshape({1})));
}

ShelfValue Shelf::min() const {
  if (const auto fast = observed_extreme_in_place(*this, true)) {
    return ShelfValue(Shelf(*fast));
  }
  auto observed = has_mask() ? dropnull() : *this;
  PLUSS_CHECK(observed.size() > 0, "Shelf::min on an empty (all-null) selection");
  switch (observed.kind()) {
    case ShelfKind::Series:
      return ShelfValue(Shelf(observed.as_series().min().reshape({1})));
    case ShelfKind::Note: {
      const auto sorted = observed.arrange(true, true);
      return ShelfValue(Shelf(make_utf8_note({std::string(sorted.as_note().at(0))})));
    }
    case ShelfKind::Timeline: {
      const auto sorted = observed.arrange(true, true);
      const auto ticks = sorted.as_timeline().ticks();
      return ShelfValue(Shelf(rebuild_timeline_like(sorted.as_timeline(), {ticks.front()})));
    }
    case ShelfKind::Duration: {
      const auto sorted = observed.arrange(true, true);
      return ShelfValue(Shelf(pluss::duration::nanos(
          std::vector<std::int64_t>{sorted.as_duration().host().front()})));
    }
  }
  PLUSS_FAIL("Shelf::min: unsupported payload kind");
}

ShelfValue Shelf::max() const {
  if (const auto fast = observed_extreme_in_place(*this, false)) {
    return ShelfValue(Shelf(*fast));
  }
  auto observed = has_mask() ? dropnull() : *this;
  PLUSS_CHECK(observed.size() > 0, "Shelf::max on an empty (all-null) selection");
  switch (observed.kind()) {
    case ShelfKind::Series:
      return ShelfValue(Shelf(observed.as_series().max().reshape({1})));
    case ShelfKind::Note: {
      const auto sorted = observed.arrange(false, true);
      return ShelfValue(Shelf(make_utf8_note({std::string(sorted.as_note().at(0))})));
    }
    case ShelfKind::Timeline: {
      const auto sorted = observed.arrange(false, true);
      const auto ticks = sorted.as_timeline().ticks();
      return ShelfValue(Shelf(rebuild_timeline_like(sorted.as_timeline(), {ticks.front()})));
    }
    case ShelfKind::Duration: {
      const auto sorted = observed.arrange(false, true);
      return ShelfValue(Shelf(pluss::duration::nanos(
          std::vector<std::int64_t>{sorted.as_duration().host().front()})));
    }
  }
  PLUSS_FAIL("Shelf::max: unsupported payload kind");
}

// The row of the smallest or largest observed cell (nothing when none is observed, or the column is not readable in place: the general route answers).
std::optional<std::int64_t> observed_arg_extreme_in_place(const Shelf& shelf, bool want_min) {
  const auto found = detail::arg_extreme_of(shelf, want_min);
  if (!found || found->observed == 0) return std::nullopt;
  return found->row;
}

ShelfValue Shelf::csmin() const {
  PLUSS_CHECK(size() > 0, "Shelf::csmin on an empty Shelf");
  if (const auto fast = observed_arg_extreme_in_place(*this, true)) {
    const std::array<std::int64_t, 1> index{*fast};
    return ShelfValue(caselbl().take(std::span<const std::int64_t>(index.data(), index.size())));
  }
  std::int64_t best = -1;
  for (std::int64_t row = 0; row < size(); ++row) {
    if (!is_valid(row)) {
      continue;
    }
    if (best < 0 || compare_rows(row, best, true) < 0) {
      best = row;
    }
  }
  PLUSS_CHECK(best >= 0, "Shelf::csmin on an all-null Shelf");
  const std::array<std::int64_t, 1> index{best};
  return ShelfValue(caselbl().take(std::span<const std::int64_t>(index.data(), index.size())));
}

ShelfValue Shelf::csmax() const {
  PLUSS_CHECK(size() > 0, "Shelf::csmax on an empty Shelf");
  if (const auto fast = observed_arg_extreme_in_place(*this, false)) {
    const std::array<std::int64_t, 1> index{*fast};
    return ShelfValue(caselbl().take(std::span<const std::int64_t>(index.data(), index.size())));
  }
  std::int64_t best = -1;
  for (std::int64_t row = 0; row < size(); ++row) {
    if (!is_valid(row)) {
      continue;
    }
    if (best < 0 || compare_rows(row, best, true) > 0) {
      best = row;
    }
  }
  PLUSS_CHECK(best >= 0, "Shelf::csmax on an all-null Shelf");
  const std::array<std::int64_t, 1> index{best};
  return ShelfValue(caselbl().take(std::span<const std::int64_t>(index.data(), index.size())));
}

ShelfValue Shelf::var(bool unbiased) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::var is only valid for Series payload");
  auto s = as_series();
  if (has_mask()) {
    s = s.masked_select(notnull().as_series());
  }
  if (is_numeric_series_type(s)) {
    s = s.to(
        s.platform() == pluss::codem::Platform::CPU
            ? pluss::codem::ScalarType::Float64
            : pluss::codem::ScalarType::Float32);
  }
  PLUSS_CHECK(s.numel() > 0, "Shelf::var on an empty (all-null) selection");
  return ShelfValue(Shelf(s.var(unbiased).reshape({1})));
}

ShelfValue Shelf::std(bool unbiased) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::std is only valid for Series payload");
  auto s = as_series();
  if (has_mask()) {
    s = s.masked_select(notnull().as_series());
  }
  if (is_numeric_series_type(s)) {
    s = s.to(
        s.platform() == pluss::codem::Platform::CPU
            ? pluss::codem::ScalarType::Float64
            : pluss::codem::ScalarType::Float32);
  }
  PLUSS_CHECK(s.numel() > 0, "Shelf::std on an empty (all-null) selection");
  return ShelfValue(Shelf(s.std(unbiased).reshape({1})));
}

double Shelf::corr(const Shelf& other, ShelfCorrMethod method) const {
  PLUSS_CHECK(kind() == ShelfKind::Series && other.kind() == ShelfKind::Series,
              "Shelf::corr: both operands must be Series");
  PLUSS_CHECK(is_numeric_series_type(as_series()) && is_numeric_series_type(other.as_series()),
              "Shelf::corr: both operands must be numeric Series");
  const auto aligned = align_shelf_pair_for_cases_(*this, other, "Shelf::corr");
  if (aligned.aligned) {
    return aligned.left.corr(aligned.right, method);
  }

  if (method == ShelfCorrMethod::Pearson) {
    // On the CPU the moments of the usable pairs (observed and finite) are found in two passes over the cells where they are.
    if (const auto m = detail::pair_moments_of(*this, other, true)) {
      if (m->n < 2 || !(m->sxx > 0.0) || !(m->syy > 0.0)) {
        return std::numeric_limits<double>::quiet_NaN();
      }
      const double corr = m->sxy / std::sqrt(m->sxx * m->syy);
      return std::isfinite(corr) ? std::clamp(corr, -1.0, 1.0) : std::numeric_limits<double>::quiet_NaN();
    }
  }
  auto lhs = as_series().to(pluss::codem::ScalarType::Float64);
  auto rhs = other.as_series().to(pluss::codem::ScalarType::Float64);

  auto valid = lhs.isfinite().logical_and(rhs.isfinite());
  if (has_mask()) {
    valid = valid.logical_and(notnull().as_series());
  }
  if (other.has_mask()) {
    valid = valid.logical_and(other.notnull().as_series());
  }

  const auto lhs_valid = lhs.masked_select(valid);
  const auto rhs_valid = rhs.masked_select(valid);
  if (lhs_valid.numel() < 2 || rhs_valid.numel() < 2 || lhs_valid.numel() != rhs_valid.numel()) {
    return std::numeric_limits<double>::quiet_NaN();
  }

  switch (method) {
    case ShelfCorrMethod::Pearson: {
      // Vectorized Pearson path: keep heavy math in Series kernels.
      const auto mean_l = lhs_valid.mean().item<double>();
      const auto mean_r = rhs_valid.mean().item<double>();
      const auto dl = lhs_valid - mean_l;
      const auto dr = rhs_valid - mean_r;
      const auto sxy = (dl * dr).sum().item<double>();
      const auto sxx = (dl * dl).sum().item<double>();
      const auto syy = (dr * dr).sum().item<double>();

      if (!(sxx > 0.0) || !(syy > 0.0)) {
        return std::numeric_limits<double>::quiet_NaN();
      }
      const double corr = sxy / std::sqrt(sxx * syy);
      if (!std::isfinite(corr)) {
        return std::numeric_limits<double>::quiet_NaN();
      }
      return std::clamp(corr, -1.0, 1.0);
    }
    case ShelfCorrMethod::Spearman: {
      const auto x = lhs_valid.host<double>();
      const auto y = rhs_valid.host<double>();
      const auto rx = rank_average_ties_(x);
      const auto ry = rank_average_ties_(y);
      return pearson_corr_from_vectors_(rx, ry);
    }
    case ShelfCorrMethod::KendallTau: {
      const auto x = lhs_valid.host<double>();
      const auto y = rhs_valid.host<double>();
      return kendall_tau_b_from_vectors_(x, y);
    }
    default: {
      const auto mean_l = lhs_valid.mean().item<double>();
      const auto mean_r = rhs_valid.mean().item<double>();
      const auto dl = lhs_valid - mean_l;
      const auto dr = rhs_valid - mean_r;
      const auto sxy = (dl * dr).sum().item<double>();
      const auto sxx = (dl * dl).sum().item<double>();
      const auto syy = (dr * dr).sum().item<double>();
      if (!(sxx > 0.0) || !(syy > 0.0)) {
        return std::numeric_limits<double>::quiet_NaN();
      }
      const double corr = sxy / std::sqrt(sxx * syy);
      if (!std::isfinite(corr)) {
        return std::numeric_limits<double>::quiet_NaN();
      }
      return std::clamp(corr, -1.0, 1.0);
    }
  }
}

Shelf Shelf::lower() const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::lower: expected Note payload");
  return Shelf(as_note().lower(), validity_mask());
}

Shelf Shelf::strip() const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::strip is only valid for Note payload");
  return Shelf(as_note().strip(), validity_mask());
}

Shelf Shelf::strip(std::string_view chars) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::strip(chars) is only valid for Note payload");
  return Shelf(as_note().strip(chars), validity_mask());
}

Shelf Shelf::lstrip() const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::lstrip is only valid for Note payload");
  return Shelf(as_note().lstrip(), validity_mask());
}

Shelf Shelf::lstrip(std::string_view chars) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::lstrip(chars) is only valid for Note payload");
  return Shelf(as_note().lstrip(chars), validity_mask());
}

Shelf Shelf::rstrip() const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::rstrip is only valid for Note payload");
  return Shelf(as_note().rstrip(), validity_mask());
}

Shelf Shelf::rstrip(std::string_view chars) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::rstrip(chars) is only valid for Note payload");
  return Shelf(as_note().rstrip(chars), validity_mask());
}

namespace {

std::optional<pluss::Series> nullify_matches_mask(const Shelf& t, const pluss::Series& matches, bool& changed) {
  // The cells that are valid now and hit by the mask turn missing; the flags are combined as Series, not read cell by cell.
  const bool masked = detail::has_mask(t);
  const auto newly_missing = masked ? matches.logical_and(*detail::validity_mask(t)) : matches;
  changed = newly_missing.count(true).host<std::int64_t>().front() > 0;
  if (!changed) {
    return detail::validity_mask(t);
  }
  return masked ? detail::validity_mask(t)->logical_and(matches.logical_not()) : matches.logical_not();
}

} // namespace

Shelf Shelf::replace(std::string_view from, std::string_view to) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::replace: expected Note payload");
  return Shelf(as_note().replace(from, to), validity_mask());
}

Shelf Shelf::replace(double from, double to) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::replace(double, double) is only valid for Series payload");
  // NaN is never equal to anything, so a NaN `from` selects the NaN values instead.
  auto mask = std::isnan(from) ? isnan().as_series() : compare(from, ShelfBinaryCompareOp::Eq).as_series();
  return Shelf(pluss::series::where(mask, to, as_series()), validity_mask());
}

Shelf Shelf::replace(double from, pluss::null_t) const {
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::replace(double, null) is only valid for Series payload");
  bool changed = false;
  const auto matches = std::isnan(from) ? isnan().as_series() : compare(from, ShelfBinaryCompareOp::Eq).as_series();
  const auto new_mask = nullify_matches_mask(*this, matches, changed);
  if (!changed) {
    return *this;
  }
  return Shelf(as_series(), new_mask);
}

Shelf Shelf::replace(pluss::null_t, double to) const {
  return fillnull(to);
}

Shelf Shelf::replace(const pluss::Series& from, const pluss::Series& to) const {
  PLUSS_CHECK(from.defined(), "Shelf::replace(Series, Series): from Series is undefined");
  PLUSS_CHECK(to.defined(), "Shelf::replace(Series, Series): to Series is undefined");
  PLUSS_CHECK(from.numel() == 1, "Shelf::replace(Series, Series): from Series must be scalar");
  PLUSS_CHECK(to.numel() == 1, "Shelf::replace(Series, Series): to Series must be scalar");
  double lhs = 0.0;
  double rhs = 0.0;
  PLUSS_CHECK(extract_numeric_value(from, 0, lhs),
              "Shelf::replace(Series, Series): from Series must be numeric or bool");
  PLUSS_CHECK(extract_numeric_value(to, 0, rhs),
              "Shelf::replace(Series, Series): to Series must be numeric or bool");
  return replace(lhs, rhs);
}

Shelf Shelf::replace(const pluss::Series& from, pluss::null_t to) const {
  PLUSS_CHECK(from.defined(), "Shelf::replace(Series, null): from Series is undefined");
  PLUSS_CHECK(from.numel() == 1, "Shelf::replace(Series, null): from Series must be scalar");
  double lhs = 0.0;
  PLUSS_CHECK(extract_numeric_value(from, 0, lhs),
              "Shelf::replace(Series, null): from Series must be numeric or bool");
  return replace(lhs, to);
}

Shelf Shelf::replace(pluss::null_t from, const pluss::Series& to) const {
  PLUSS_CHECK(to.defined(), "Shelf::replace(null, Series): to Series is undefined");
  PLUSS_CHECK(to.numel() == 1, "Shelf::replace(null, Series): to Series must be scalar");
  double rhs = 0.0;
  PLUSS_CHECK(extract_numeric_value(to, 0, rhs),
              "Shelf::replace(null, Series): to Series must be numeric or bool");
  return replace(from, rhs);
}

Shelf Shelf::replace(const pluss::Note& from, const pluss::Note& to) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::replace(Note, Note) is only valid for Note payload");
  PLUSS_CHECK(from.defined(), "Shelf::replace(Note, Note): from Note is undefined");
  PLUSS_CHECK(to.defined(), "Shelf::replace(Note, Note): to Note is undefined");
  PLUSS_CHECK(from.numel() == 1, "Shelf::replace(Note, Note): from Note must be scalar");
  PLUSS_CHECK(to.numel() == 1, "Shelf::replace(Note, Note): to Note must be scalar");

  const auto from_text = std::string(from.at(0));
  const auto to_text = std::string(to.at(0));
  const auto valid = has_mask() ? validity_mask()->host<bool>()
                                         : std::vector<bool>(static_cast<std::size_t>(size()), true);
  std::vector<std::string> values;
  values.reserve(static_cast<std::size_t>(size()));
  bool changed = false;
  for (std::int64_t i = 0; i < size(); ++i) {
    auto text = std::string(as_note().at(i));
    if (valid[static_cast<std::size_t>(i)] && text == from_text) {
      text = to_text;
      changed = true;
    }
    values.push_back(std::move(text));
  }
  if (!changed) {
    return *this;
  }
  return Shelf(rebuild_note_like(as_note(), values), validity_mask());
}

Shelf Shelf::replace(const pluss::Note& from, pluss::null_t to) const {
  PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::replace(Note, null) is only valid for Note payload");
  PLUSS_CHECK(from.defined(), "Shelf::replace(Note, null): from Note is undefined");
  PLUSS_CHECK(from.numel() == 1, "Shelf::replace(Note, null): from Note must be scalar");

  const auto from_text = std::string(from.at(0));
  auto valid = has_mask() ? validity_mask()->host<bool>()
                                   : std::vector<bool>(static_cast<std::size_t>(size()), true);
  bool changed = false;
  for (std::int64_t i = 0; i < size(); ++i) {
    const auto idx = static_cast<std::size_t>(i);
    if (valid[idx] && as_note().at(i) == from_text) {
      valid[idx] = false;
      changed = true;
    }
  }
  if (!changed) {
    return *this;
  }
  return Shelf(as_note(), optional_mask_from_valid(valid));
}

Shelf Shelf::replace(pluss::null_t, const pluss::Note& to) const {
  PLUSS_CHECK(to.defined(), "Shelf::replace(null, Note): to Note is undefined");
  PLUSS_CHECK(to.numel() == 1, "Shelf::replace(null, Note): to Note must be scalar");
  return fillnull(to.at(0));
}

namespace {
// Which entries of a Timeline / Duration shelf equal one scalar value. (A positional compare needs two equal-length operands; a
// replacement value is a single value that is matched against every entry.)
pluss::Series timeline_scalar_matches_(const pluss::Timeline& column, const pluss::Timeline& value) {
  const auto ticks = column.ticks();
  const auto target = value.ticks()[0];
  std::vector<bool> hit(ticks.size());
  for (std::size_t i = 0; i < ticks.size(); ++i) hit[i] = ticks[i] == target;
  return pluss::make_series(hit);
}
pluss::Series duration_scalar_matches_(const pluss::Duration& column, const pluss::Duration& value) {
  const auto ticks = column.host();
  const auto target = value.host().front();
  std::vector<bool> hit(ticks.size());
  for (std::size_t i = 0; i < ticks.size(); ++i) hit[i] = ticks[i] == target;
  return pluss::make_series(hit);
}
}  // namespace

Shelf Shelf::replace(const pluss::Timeline& from, const pluss::Timeline& to) const {
  PLUSS_CHECK(kind() == ShelfKind::Timeline,
              "Shelf::replace(Timeline, Timeline) is only valid for Timeline payload");
  PLUSS_CHECK(from.defined(), "Shelf::replace(Timeline, Timeline): from Timeline is undefined");
  PLUSS_CHECK(to.defined(), "Shelf::replace(Timeline, Timeline): to Timeline is undefined");
  PLUSS_CHECK(from.numel() == 1, "Shelf::replace(Timeline, Timeline): from Timeline must be scalar");
  PLUSS_CHECK(to.numel() == 1, "Shelf::replace(Timeline, Timeline): to Timeline must be scalar");

  const auto keep = timeline_scalar_matches_(as_timeline(), from).logical_not();
  return Shelf(as_timeline().where(keep, to), validity_mask());
}

Shelf Shelf::replace(const pluss::Timeline& from, pluss::null_t to) const {
  PLUSS_CHECK(kind() == ShelfKind::Timeline,
              "Shelf::replace(Timeline, null) is only valid for Timeline payload");
  PLUSS_CHECK(from.defined(), "Shelf::replace(Timeline, null): from Timeline is undefined");
  PLUSS_CHECK(from.numel() == 1, "Shelf::replace(Timeline, null): from Timeline must be scalar");
  bool changed = false;
  const auto new_mask = nullify_matches_mask(*this, timeline_scalar_matches_(as_timeline(), from), changed);
  if (!changed) {
    return *this;
  }
  return Shelf(as_timeline(), new_mask);
}

Shelf Shelf::replace(pluss::null_t, const pluss::Timeline& to) const {
  return fillnull(to);
}

Shelf Shelf::replace(
    const pluss::Duration& from,
    const pluss::Duration& to) const {
  PLUSS_CHECK(kind() == ShelfKind::Duration,
              "Shelf::replace(Duration, Duration) is only valid for Duration payload");
  PLUSS_CHECK(from.defined() && from.numel() == 1,
              "Shelf::replace(Duration, Duration): from must contain exactly one value");
  PLUSS_CHECK(to.defined() && to.numel() == 1,
              "Shelf::replace(Duration, Duration): to must contain exactly one value");
  const auto from_scalar = pluss::duration::nanos(from.host().front());
  const auto to_scalar = pluss::duration::nanos(to.host().front());
  return Shelf(
      as_duration().where(as_duration().ne(from_scalar), to_scalar),
      validity_mask());
}

Shelf Shelf::replace(const pluss::Duration& from, pluss::null_t) const {
  PLUSS_CHECK(kind() == ShelfKind::Duration,
              "Shelf::replace(Duration, null) is only valid for Duration payload");
  PLUSS_CHECK(from.defined() && from.numel() == 1,
              "Shelf::replace(Duration, null): from must contain exactly one value");
  bool changed = false;
  const auto new_mask = nullify_matches_mask(
      *this, duration_scalar_matches_(as_duration(), from), changed);
  return changed ? Shelf(as_duration(), new_mask) : *this;
}

Shelf Shelf::replace(pluss::null_t, const pluss::Duration& to) const {
  return fillnull(to);
}

Shelf Shelf::has(double value) const {
  return eq(value);
}

Shelf Shelf::has(std::string_view value) const {
  return eq(value);
}

Shelf Shelf::has(const Shelf& values) const {
  PLUSS_CHECK(values.defined(), "Shelf::has: values Shelf is undefined");
  auto out = Shelf(pluss::series::zeros({size()}, pluss::codem::ScalarType::Bool));
  if (detail::has_labels(*this)) {
    out = detail::with_labels(out, detail::display_labels(*this));
  }
  // The numeric fast path routes through has(double) -> eq(double), which only
  // accepts a Series-backed receiver. Take it only when *this* is numeric too;
  // otherwise fall back to string-form comparison (matching how freq()/
  // distinct()/duplicated() group across payload kinds) so that, e.g.,
  // note_shelf.has(numeric_shelf) yields all-false instead of throwing.
  const bool self_numeric = kind() == ShelfKind::Series && is_numeric_series_type(as_series());
  // Numbers with no missing cell and no NaN on either side: the values go into one flat table and each cell is looked up once.
  if (self_numeric && values.kind() == ShelfKind::Series && is_numeric_series_type(values.as_series()) && !detail::has_mask(*this) && !detail::has_mask(values) &&
      as_series().is_cpu() && values.as_series().is_cpu() && !label_is_complex_(as_series()) && !label_is_complex_(values.as_series())) {
    // Only two columns of one type take this path; a mix of types (a float against an integer) keeps the comparison of each value in turn.
    std::vector<std::uint64_t> own_words, wanted_words;
    if (as_series().scalar_type() == values.as_series().scalar_type() && detail::key_words(*this, own_words) &&
        detail::key_words(values, wanted_words)) {
      constexpr std::uint64_t kNan = 0x7ff8000000000001ULL;
      const bool any_nan = std::find(own_words.begin(), own_words.end(), kNan) != own_words.end() ||
                           std::find(wanted_words.begin(), wanted_words.end(), kNan) != wanted_words.end();
      if (!any_nan) {
        detail::KeyTable table(own_words.size() + wanted_words.size());
        bool added = false;
        for (const auto w : wanted_words) table.find_or_add(w, added);
        const auto members = table.size();
        auto flags = pluss::series::zeros({size()}, pluss::codem::ScalarType::Bool);
        auto* hit = reinterpret_cast<bool*>(flags.raw_data());
        for (std::size_t i = 0; i < own_words.size(); ++i) {
          // the first `members` ids belong to the wanted values: a cell is one of them when its id is among those
          hit[i] = table.find_or_add(own_words[i], added) < static_cast<std::int64_t>(members);
        }
        auto result = Shelf(flags);
        if (detail::has_labels(*this)) {
          result = detail::with_labels(result, detail::display_labels(*this));
        }
        return result;
      }
    }
  }
  for (std::int64_t i = 0; i < values.size(); ++i) {
    if (!values.is_valid(i)) {
      continue;
    }
    if (self_numeric && values.kind() == ShelfKind::Series &&
        is_numeric_series_type(values.as_series())) {
      double scalar = 0.0;
      PLUSS_CHECK(extract_numeric_value(values.as_series(), i, scalar),
                  "Shelf::has: failed to extract numeric membership value");
      out = out.lor(has(scalar));
    } else {
      out = out.lor(has(shelf_scalar_string_at(values, i)));
    }
  }
  return out;
}

Shelf Shelf::year() const {
  if (kind() == ShelfKind::Timeline) {
    return Shelf(as_timeline().year(), validity_mask());
  }
  PLUSS_FAIL("Shelf::year is only valid for Timeline payload");
}

Shelf Shelf::month() const {
  if (kind() == ShelfKind::Timeline) {
    return Shelf(as_timeline().month(), validity_mask());
  }
  PLUSS_FAIL("Shelf::month is only valid for Timeline payload");
}

Shelf Shelf::day() const {
  if (kind() == ShelfKind::Timeline) {
    return Shelf(as_timeline().day(), validity_mask());
  }
  PLUSS_FAIL("Shelf::day is only valid for Timeline payload");
}

Shelf Shelf::hour() const {
  if (kind() == ShelfKind::Timeline) {
    return Shelf(as_timeline().hour(), validity_mask());
  }
  PLUSS_FAIL("Shelf::hour is only valid for Timeline payload");
}

Shelf Shelf::math_(double other, ShelfBinaryMathOp op, bool reverse) const {
  if (kind() != ShelfKind::Series || !is_numeric_series_type(as_series())) {
    return *this;
  }
  return carry_case_labels_for_alignment_(
      Shelf(apply_math_series_scalar(as_series(), other, op, reverse), validity_mask()),
      *this);
}

Shelf Shelf::math_(const Shelf& other, ShelfBinaryMathOp op) const {
  if (kind() != ShelfKind::Series || !is_numeric_series_type(as_series())) {
    return *this;
  }
  PLUSS_CHECK(other.kind() == ShelfKind::Series && is_numeric_series_type(other.as_series()),
              "Shelf::math_: rhs must be numeric Series");
  return aligned_numeric_binary_(*this, other, op, "Shelf::math_");
}

Shelf Shelf::compare(double other, ShelfBinaryCompareOp op) const {
  if (kind() == ShelfKind::Series) {
    return carry_case_labels_for_alignment_(
        Shelf(apply_compare_series_scalar(as_series(), other, op), validity_mask()),
        *this);
  }

  auto out = pluss::series::zeros({size()}, pluss::codem::ScalarType::Bool);
  auto* p = reinterpret_cast<bool*>(out.raw_data());

  std::optional<std::vector<bool>> valid;
  if (has_mask()) {
    valid = validity_mask()->host<bool>();
  }

  for (std::int64_t i = 0; i < size(); ++i) {
    if (valid.has_value() && !(*valid)[static_cast<std::size_t>(i)]) {
      p[i] = false;
      continue;
    }
    const auto text = shelf_scalar_string_at(*this, i);
    double num = 0.0;
    bool bv = false;
    if (parse_double_exact(text, num)) {
      p[i] = compare_numbers(num, other, op);
    } else if (parse_bool_like(text, bv)) {
      p[i] = compare_numbers(bv ? 1.0 : 0.0, other, op);
    } else {
      // Text that is not a number is not equal to any number, so only "not equal" holds.
      p[i] = (op == ShelfBinaryCompareOp::Ne);
    }
  }
  return carry_case_labels_for_alignment_(Shelf(out, validity_mask()), *this);
}

Shelf Shelf::compare(std::string_view other, ShelfBinaryCompareOp op) const {
  if (kind() == ShelfKind::Note) {
    pluss::Note raw = pluss::note::undefined();
    switch (op) {
      case ShelfBinaryCompareOp::Eq:
        raw = (as_note() == other);
        break;
      case ShelfBinaryCompareOp::Ne:
        raw = (as_note() != other);
        break;
      case ShelfBinaryCompareOp::Lt:
        raw = (as_note() < other);
        break;
      case ShelfBinaryCompareOp::Le:
        raw = (as_note() <= other);
        break;
      case ShelfBinaryCompareOp::Gt:
        raw = (as_note() > other);
        break;
      case ShelfBinaryCompareOp::Ge:
        raw = (as_note() >= other);
        break;
    }
    return carry_case_labels_for_alignment_(Shelf(bool_series_from_u8(raw), validity_mask()), *this);
  }

  if (kind() == ShelfKind::Timeline) {
    try {
      return compare(pluss::make_timeline(other), op);
    } catch (const std::exception& e) {
      PLUSS_FAIL("Shelf::compare(string): temporal rhs literal '" + std::string(other)
                 + "' could not be parsed as Timeline: " + e.what());
    }
  }

  auto out = pluss::series::zeros({size()}, pluss::codem::ScalarType::Bool);
  auto* p = reinterpret_cast<bool*>(out.raw_data());

  std::optional<std::vector<bool>> valid;
  if (has_mask()) {
    valid = validity_mask()->host<bool>();
  }

  const std::string rhs_text(other);
  for (std::int64_t i = 0; i < size(); ++i) {
    if (valid.has_value() && !(*valid)[static_cast<std::size_t>(i)]) {
      p[i] = false;
      continue;
    }
    const auto lhs_text = shelf_scalar_string_at(*this, i);
    switch (op) {
      case ShelfBinaryCompareOp::Eq:
        p[i] = lhs_text == rhs_text;
        break;
      case ShelfBinaryCompareOp::Ne:
        p[i] = lhs_text != rhs_text;
        break;
      case ShelfBinaryCompareOp::Lt:
        p[i] = lhs_text < rhs_text;
        break;
      case ShelfBinaryCompareOp::Le:
        p[i] = lhs_text <= rhs_text;
        break;
      case ShelfBinaryCompareOp::Gt:
        p[i] = lhs_text > rhs_text;
        break;
      case ShelfBinaryCompareOp::Ge:
        p[i] = lhs_text >= rhs_text;
        break;
    }
  }
  return carry_case_labels_for_alignment_(Shelf(out, validity_mask()), *this);
}

Shelf Shelf::compare(const pluss::Series& other, ShelfBinaryCompareOp op) const {
  PLUSS_CHECK(other.defined(), "Shelf::compare(Series): rhs Series is undefined");
  if (other.dim() == 0) {
    double rhs_value = 0.0;
    PLUSS_CHECK(extract_numeric_value(other, 0, rhs_value),
                "Shelf::compare(Series): scalar rhs Series must be numeric or bool");
    return compare(rhs_value, op);
  }
  PLUSS_CHECK(other.dim() == 1, "Shelf::compare(Series): rhs Series must be scalar or 1D");
  if (other.numel() != size()) {
    throw ::pluss::Error("Shelf::compare(Series): positional comparison requires identical lengths");
  }
  return compare(Shelf(other), op);
}

Shelf Shelf::compare(const pluss::Note& other, ShelfBinaryCompareOp op) const {
  PLUSS_CHECK(other.defined(), "Shelf::compare(Note): rhs Note is undefined");
  if (other.dim() == 0) {
    return compare(other.at(0), op);
  }
  PLUSS_CHECK(other.dim() == 1, "Shelf::compare(Note): rhs Note must be scalar or 1D");
  if (other.numel() != size()) {
    throw ::pluss::Error("Shelf::compare(Note): positional comparison requires identical lengths");
  }
  return compare(Shelf(other), op);
}

Shelf Shelf::compare(const pluss::Timeline& other, ShelfBinaryCompareOp op) const {
  PLUSS_CHECK(other.defined(), "Shelf::compare(Timeline): rhs Timeline is undefined");
  if (other.dim() == 0 && kind() == ShelfKind::Timeline) {
    return carry_case_labels_for_alignment_(
        Shelf(apply_compare_timeline_timeline(as_timeline(), other, op), validity_mask()),
        *this);
  }
  PLUSS_CHECK(other.dim() == 1, "Shelf::compare(Timeline): rhs Timeline must be scalar or 1D");
  if (other.numel() != size()) {
    throw ::pluss::Error("Shelf::compare(Timeline): positional comparison requires identical lengths");
  }
  return compare(Shelf(other), op);
}

Shelf Shelf::compare(const pluss::Duration& other, ShelfBinaryCompareOp op) const {
  PLUSS_CHECK(other.defined(), "Shelf::compare(Duration): rhs Duration is undefined");
  PLUSS_CHECK(kind() == ShelfKind::Duration,
              "Shelf::compare(Duration): lhs must be Duration-backed");

  if (other.dim() == 0 || other.numel() == 1) {
    const auto scalar = other.host().front();
    const auto expanded = pluss::duration::nanos(
        std::vector<std::int64_t>(static_cast<std::size_t>(size()), scalar));
    return compare(Shelf(expanded), op);
  }
  PLUSS_CHECK(other.dim() == 1,
              "Shelf::compare(Duration): rhs Duration must be scalar or 1D");
  PLUSS_CHECK(other.numel() == size(),
              "Shelf::compare(Duration): positional comparison requires identical lengths");
  return compare(Shelf(other), op);
}

Shelf Shelf::compare(const Shelf& other, ShelfBinaryCompareOp op) const {
  if (other.size() != size()) {
    throw ::pluss::Error("Shelf::compare: positional alignment requires identical lengths");
  }
  return aligned_compare_(*this, other, op, "Shelf::compare");
}

Shelf Shelf::between(double a, double b, bool inclusive) const {
  return between(a, b, inclusive, inclusive);
}

Shelf Shelf::between(double a, double b, bool include_left, bool include_right) const {
  PLUSS_CHECK(kind() == ShelfKind::Series,
              "Shelf::between(double,double,...): requires Series payload; use temporal overloads for date/time shelves");
  PLUSS_CHECK(is_numeric_series_type(as_series()),
              "Shelf::between(double,double,...): Series payload must be numeric");

  auto lower = a;
  auto upper = b;
  if (lower > upper) {
    std::swap(lower, upper);
    std::swap(include_left, include_right);
  }

  const auto left = include_left ? compare(lower, ShelfBinaryCompareOp::Ge)
                                 : compare(lower, ShelfBinaryCompareOp::Gt);
  const auto right = include_right ? compare(upper, ShelfBinaryCompareOp::Le)
                                   : compare(upper, ShelfBinaryCompareOp::Lt);
  return (left & right);
}

Shelf Shelf::between(std::string_view lo, std::string_view hi, bool inclusive) const {
  return between(lo, hi, inclusive, inclusive);
}

Shelf Shelf::between(std::string_view lo, std::string_view hi, bool include_left, bool include_right) const {
  PLUSS_CHECK(kind() == ShelfKind::Timeline,
              "Shelf::between(string,string,...): requires Timeline payload");

  auto lower = pluss::make_timeline(lo);
  auto upper = pluss::make_timeline(hi);
  if ((lower > upper).host<bool>().front()) {
    std::swap(lower, upper);
    std::swap(include_left, include_right);
  }

  const auto axis = as_timeline();
  const auto left = include_left ? axis.ge(lower) : axis.gt(lower);
  const auto right = include_right ? axis.le(upper) : axis.lt(upper);
  return Shelf(left.logical_and(right), validity_mask());
}

Shelf Shelf::between(const Shelf& lo, const Shelf& hi, bool inclusive) const {
  return between(lo, hi, inclusive, inclusive);
}

Shelf Shelf::between(const Shelf& lo, const Shelf& hi, bool include_left, bool include_right) const {
  PLUSS_CHECK(lo.defined() && hi.defined(), "Shelf::between(Shelf,Shelf,...): lower/upper bounds must be defined");
  const auto left = include_left ? (*this >= lo) : (*this > lo);
  const auto right = include_right ? (*this <= hi) : (*this < hi);
  return (left & right);
}

int Shelf::compare_rows(std::int64_t lhs_row, std::int64_t rhs_row, bool nulls_last) const {
  const auto l = normalize_index(lhs_row, size());
  const auto r = normalize_index(rhs_row, size());

  const bool lv = is_valid(l);
  const bool rv = is_valid(r);
  if (!lv || !rv) {
    if (!lv && !rv) {
      return 0;
    }
    if (nulls_last) {
      return lv ? -1 : 1;
    }
    return lv ? 1 : -1;
  }

  auto cmp_numeric = [](double a, double b) -> int {
    if (a < b) {
      return -1;
    }
    if (a > b) {
      return 1;
    }
    return 0;
  };
  auto cmp_string = [](const std::string& a, const std::string& b) -> int {
    if (a < b) {
      return -1;
    }
    if (a > b) {
      return 1;
    }
    return 0;
  };
  auto cmp_view = [](std::string_view a, std::string_view b) -> int {
    if (a < b) {
      return -1;
    }
    if (a > b) {
      return 1;
    }
    return 0;
  };

  switch (kind()) {
    case ShelfKind::Series: {
      const auto& s = as_series();
      if (is_numeric_series_type(s)) {
        double lv_num = 0.0;
        double rv_num = 0.0;
        const bool ok_l = extract_numeric_value(s, l, lv_num);
        const bool ok_r = extract_numeric_value(s, r, rv_num);
        if (ok_l && ok_r) {
          return cmp_numeric(lv_num, rv_num);
        }
      }
      return cmp_string(shelf_scalar_string_at(*this, l), shelf_scalar_string_at(*this, r));
    }
    case ShelfKind::Note:
      return cmp_view(as_note().at(l), as_note().at(r));
    case ShelfKind::Timeline: {
      const auto lv_tick = detail::tick_at(*this, l);
      const auto rv_tick = detail::tick_at(*this, r);
      if (lv_tick < rv_tick) {
        return -1;
      }
      if (lv_tick > rv_tick) {
        return 1;
      }
      return 0;
    }
    case ShelfKind::Duration: {
      const auto lv_nanos = detail::nanos_at(*this, l);
      const auto rv_nanos = detail::nanos_at(*this, r);
      if (lv_nanos < rv_nanos) {
        return -1;
      }
      if (lv_nanos > rv_nanos) {
        return 1;
      }
      return 0;
    }
  }
  PLUSS_FAIL("Shelf::compare_rows: unsupported payload kind");
}

Shelf Shelf::window(std::int64_t window_size, ShelfWindowOp op, std::int64_t min_periods) const {
  PLUSS_CHECK(window_size > 0, "Shelf::window: window must be > 0");
  PLUSS_CHECK(min_periods > 0, "Shelf::window: min_periods must be > 0");
  PLUSS_CHECK(min_periods <= window_size, "Shelf::window: min_periods cannot exceed window");
  PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::window: only Series payload supports rolling ops");
  PLUSS_CHECK(is_numeric_series_type(as_series()), "Shelf::window: Series payload must be numeric");

  const auto n = size();
  auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
  auto* out_data = reinterpret_cast<double*>(out.raw_data());
  std::vector<bool> out_valid(static_cast<std::size_t>(n), false);

  std::vector<bool> in_valid(static_cast<std::size_t>(n), true);
  if (has_mask()) {
    in_valid = validity_mask()->host<bool>();
  }

  std::vector<double> values(static_cast<std::size_t>(n), 0.0);
  for (std::int64_t i = 0; i < n; ++i) {
    if (!in_valid[static_cast<std::size_t>(i)]) {
      continue;
    }
    double v = 0.0;
    const bool ok = extract_numeric_value(as_series(), i, v);
    PLUSS_CHECK(ok, "Shelf::window: failed numeric extraction");
    values[static_cast<std::size_t>(i)] = v;
  }

  std::vector<double> prefix_sum(static_cast<std::size_t>(n + 1), 0.0);
  std::vector<std::int64_t> prefix_count(static_cast<std::size_t>(n + 1), 0);
  for (std::int64_t i = 0; i < n; ++i) {
    prefix_sum[static_cast<std::size_t>(i + 1)] =
        prefix_sum[static_cast<std::size_t>(i)] + (in_valid[static_cast<std::size_t>(i)] ? values[static_cast<std::size_t>(i)] : 0.0);
    prefix_count[static_cast<std::size_t>(i + 1)] =
        prefix_count[static_cast<std::size_t>(i)] + (in_valid[static_cast<std::size_t>(i)] ? 1 : 0);
  }

  auto valid_count_in_window = [&](std::int64_t start, std::int64_t stop_exclusive) {
    return prefix_count[static_cast<std::size_t>(stop_exclusive)] - prefix_count[static_cast<std::size_t>(start)];
  };

  if (op == ShelfWindowOp::RollingSum || op == ShelfWindowOp::RollingMean) {
    for (std::int64_t i = 0; i < n; ++i) {
      const auto start = std::max<std::int64_t>(0, i - window_size + 1);
      const auto stop = i + 1;
      const auto cnt = valid_count_in_window(start, stop);
      if (cnt < min_periods) {
        out_data[i] = 0.0;
        continue;
      }
      const auto sum =
          prefix_sum[static_cast<std::size_t>(stop)] - prefix_sum[static_cast<std::size_t>(start)];
      out_data[i] = (op == ShelfWindowOp::RollingMean)
                        ? (sum / static_cast<double>(cnt))
                        : sum;
      out_valid[static_cast<std::size_t>(i)] = true;
    }
    return Shelf(out, optional_mask_from_valid(out_valid));
  }

  const bool is_min = (op == ShelfWindowOp::RollingMin);
  std::deque<std::int64_t> mono;
  for (std::int64_t i = 0; i < n; ++i) {
    if (in_valid[static_cast<std::size_t>(i)]) {
      while (!mono.empty()) {
        const auto back_idx = mono.back();
        const auto lhs = values[static_cast<std::size_t>(back_idx)];
        const auto rhs = values[static_cast<std::size_t>(i)];
        const bool pop = is_min ? (lhs >= rhs) : (lhs <= rhs);
        if (!pop) {
          break;
        }
        mono.pop_back();
      }
      mono.push_back(i);
    }

    const auto start = std::max<std::int64_t>(0, i - window_size + 1);
    while (!mono.empty() && mono.front() < start) {
      mono.pop_front();
    }

    const auto cnt = valid_count_in_window(start, i + 1);
    if (cnt < min_periods || mono.empty()) {
      out_data[i] = 0.0;
      continue;
    }
    out_data[i] = values[static_cast<std::size_t>(mono.front())];
    out_valid[static_cast<std::size_t>(i)] = true;
  }

  return Shelf(out, optional_mask_from_valid(out_valid));
}

namespace {

std::int64_t cast_days_from_civil_(std::int64_t y, unsigned m, unsigned d) noexcept {
  y -= m <= 2;
  const auto era = (y >= 0 ? y : y - 399) / 400;
  const auto yoe = static_cast<unsigned>(y - era * 400);
  const auto doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const auto doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

bool cast_parse_ndigits_(std::string_view text,
                         std::size_t start,
                         std::size_t count,
                         int* out) {
  PLUSS_CHECK(out != nullptr, "cast_parse_ndigits_: output pointer is null");
  if (start + count > text.size()) return false;
  int value = 0;
  for (std::size_t i = 0; i < count; ++i) {
    const char ch = text[start + i];
    if (ch < '0' || ch > '9') return false;
    value = value * 10 + static_cast<int>(ch - '0');
  }
  *out = value;
  return true;
}

std::optional<std::int64_t> cast_timeline_tick_from_fixed_pattern_(
    std::string_view text,
    std::string_view pattern) {
  auto build = [](int y, int mo, int d, int hh, int mm, int ss) -> std::optional<std::int64_t> {
    const auto ymd = std::chrono::year(y) / std::chrono::month(static_cast<unsigned>(mo)) /
        std::chrono::day(static_cast<unsigned>(d));
    if (!ymd.ok()) return std::nullopt;
    if (hh < 0 || hh > 23 || mm < 0 || mm > 59 || ss < 0 || ss > 60) return std::nullopt;
    const auto seconds =
        cast_days_from_civil_(y, static_cast<unsigned>(mo), static_cast<unsigned>(d)) * 86'400LL +
        static_cast<std::int64_t>(hh) * 3'600LL +
        static_cast<std::int64_t>(mm) * 60LL +
        static_cast<std::int64_t>(ss);
    if (seconds < std::numeric_limits<std::int64_t>::min() / 1'000'000'000LL ||
        seconds > std::numeric_limits<std::int64_t>::max() / 1'000'000'000LL) {
      return std::nullopt;
    }
    return seconds * 1'000'000'000LL;
  };

  int y = 0;
  int mo = 0;
  int d = 0;
  int hh = 0;
  int mm = 0;
  int ss = 0;

  if (pattern == "%Y-%m-%d") {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return std::nullopt;
    if (!cast_parse_ndigits_(text, 0, 4, &y) ||
        !cast_parse_ndigits_(text, 5, 2, &mo) ||
        !cast_parse_ndigits_(text, 8, 2, &d)) {
      return std::nullopt;
    }
    return build(y, mo, d, 0, 0, 0);
  }

  if (pattern == "%Y/%m/%d") {
    if (text.size() != 10 || text[4] != '/' || text[7] != '/') return std::nullopt;
    if (!cast_parse_ndigits_(text, 0, 4, &y) ||
        !cast_parse_ndigits_(text, 5, 2, &mo) ||
        !cast_parse_ndigits_(text, 8, 2, &d)) {
      return std::nullopt;
    }
    return build(y, mo, d, 0, 0, 0);
  }

  if (pattern == "%Y-%m-%d %H:%M:%S" || pattern == "%Y-%m-%dT%H:%M:%S") {
    const char sep = pattern == "%Y-%m-%dT%H:%M:%S" ? 'T' : ' ';
    if (text.size() != 19 || text[4] != '-' || text[7] != '-' || text[10] != sep || text[13] != ':' || text[16] != ':') {
      return std::nullopt;
    }
    if (!cast_parse_ndigits_(text, 0, 4, &y) ||
        !cast_parse_ndigits_(text, 5, 2, &mo) ||
        !cast_parse_ndigits_(text, 8, 2, &d) ||
        !cast_parse_ndigits_(text, 11, 2, &hh) ||
        !cast_parse_ndigits_(text, 14, 2, &mm) ||
        !cast_parse_ndigits_(text, 17, 2, &ss)) {
      return std::nullopt;
    }
    return build(y, mo, d, hh, mm, ss);
  }

  if (pattern == "%Y/%m/%d %H:%M:%S") {
    if (text.size() != 19 || text[4] != '/' || text[7] != '/' || text[10] != ' ' || text[13] != ':' || text[16] != ':') {
      return std::nullopt;
    }
    if (!cast_parse_ndigits_(text, 0, 4, &y) ||
        !cast_parse_ndigits_(text, 5, 2, &mo) ||
        !cast_parse_ndigits_(text, 8, 2, &d) ||
        !cast_parse_ndigits_(text, 11, 2, &hh) ||
        !cast_parse_ndigits_(text, 14, 2, &mm) ||
        !cast_parse_ndigits_(text, 17, 2, &ss)) {
      return std::nullopt;
    }
    return build(y, mo, d, hh, mm, ss);
  }

  return std::nullopt;
}

std::optional<std::int64_t> cast_timeline_tick_from_pattern_(
    std::string_view text,
    std::string_view pattern) {
  if (const auto fixed = cast_timeline_tick_from_fixed_pattern_(text, pattern); fixed.has_value()) {
    return fixed;
  }
  std::tm tm{};
  tm.tm_mday = 1;
  std::istringstream input{std::string(text)};
  const auto fmt = std::string(pattern);
  input >> std::get_time(&tm, fmt.c_str());
  if (input.fail()) {
    return std::nullopt;
  }
  input >> std::ws;
  if (!input.eof()) {
    return std::nullopt;
  }
  const auto year = static_cast<std::int64_t>(tm.tm_year) + 1900;
  const auto month = static_cast<unsigned>(tm.tm_mon + 1);
  const auto day = static_cast<unsigned>(tm.tm_mday);
  if (month < 1 || month > 12 || day < 1 || day > 31 ||
      tm.tm_hour < 0 || tm.tm_hour > 23 ||
      tm.tm_min < 0 || tm.tm_min > 59 ||
      tm.tm_sec < 0 || tm.tm_sec > 60) {
    return std::nullopt;
  }
  const auto seconds =
      cast_days_from_civil_(year, month, day) * 86'400LL +
      static_cast<std::int64_t>(tm.tm_hour) * 3'600LL +
      static_cast<std::int64_t>(tm.tm_min) * 60LL +
      static_cast<std::int64_t>(tm.tm_sec);
  if (seconds < std::numeric_limits<std::int64_t>::min() / 1'000'000'000LL ||
      seconds > std::numeric_limits<std::int64_t>::max() / 1'000'000'000LL) {
    return std::nullopt;
  }
  return seconds * 1'000'000'000LL;
}

std::optional<std::int64_t> cast_timeline_tick_from_utf8_(std::string_view text) {
  std::array<std::string_view, 1> views{text};
  std::array<std::int64_t, 1> shape{1};
  try {
    const auto parsed = pluss::codeh::ops_internal::timeline_from_utf8(
        std::span<const std::string_view>(views.data(), views.size()),
        std::span<const std::int64_t>(shape.data(), shape.size()));
    auto ticks = parsed.ticks();
    if (ticks.empty() || !parsed.isvalid().all().item<bool>()) {
      return std::nullopt;
    }
    return ticks.front();
  } catch (...) {
    return std::nullopt;
  }
}

Shelf cast_note_to_timeline_(
    const Shelf& source,
    const ShelfCastOptions& options,
    std::string_view where) {
  const auto n = source.size();
  std::vector<std::int64_t> ticks(static_cast<std::size_t>(n), 0);
  std::vector<bool> valid = pluss::table::detail::has_mask(source)
      ? pluss::table::detail::validity_mask(source)->host<bool>()
      : std::vector<bool>(static_cast<std::size_t>(n), true);
  const auto& notes = source.as_note();
  for (std::int64_t i = 0; i < n; ++i) {
    const auto pos = static_cast<std::size_t>(i);
    if (!valid[pos]) {
      valid[pos] = false;
      continue;
    }
    const auto text = notes.at(i);
    const auto tick = options.format.empty()
                          ? cast_timeline_tick_from_utf8_(text)
                          : cast_timeline_tick_from_pattern_(text, options.format);
    if (tick.has_value()) {
      ticks[pos] = *tick;
      continue;
    }
    if (options.invalid == ParseInvalid::Null) {
      valid[pos] = false;
      continue;
    }
    PLUSS_FAIL(std::string(where) + ": could not parse datetime value '" + std::string(text) + "'");
  }
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(ticks.size())};
  auto out = pluss::codeh::ops_internal::timeline_from_epoch_nanos(
      std::span<const std::int64_t>(ticks.data(), ticks.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
  return Shelf(out, bool_series_from_bools(valid));
}

std::optional<std::int64_t> cast_duration_nanos_from_text_(std::string_view text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
    text.remove_prefix(1);
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
    text.remove_suffix(1);
  }
  if (text.empty()) {
    return std::nullopt;
  }

  std::int64_t nanos = 0;
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), nanos);
  if (error != std::errc{} || end != text.data() + text.size()) {
    // Not whole nanoseconds: the ISO 8601 form a duration prints as (PT1S, P2DT3H) is read back exactly. Text with
    // abbreviated units such as "1s" is still refused, because no unit is guessed.
    return pluss::codeh::detail::impl_duration_from_iso(text);
  }
  return nanos;
}

} // namespace

ShelfCastAccessor Shelf::cast() const {
  return ShelfCastAccessor(*this);
}

ShelfCastAccessor Shelf::cast(const ShelfCastOptions& options) const {
  return ShelfCastAccessor(*this, options);
}

ShelfCastAccessor::ShelfCastAccessor(Shelf base, ShelfCastOptions options)
    : base_(std::move(base)), options_(std::move(options)) {}

Shelf ShelfCastAccessor::series() const {
  return base_.cast_(ShelfCastTarget::Series, options_);
}

Shelf ShelfCastAccessor::note() const {
  return base_.cast_(ShelfCastTarget::Note, options_);
}

Shelf ShelfCastAccessor::timeline() const {
  return base_.cast_(ShelfCastTarget::Timeline, options_);
}

Shelf ShelfCastAccessor::duration() const {
  return base_.cast_(ShelfCastTarget::Duration, options_);
}

Shelf Shelf::cast_(ShelfCastTarget target, std::optional<pluss::codem::ScalarType> series_dtype) const {
  return cast_(target, ShelfCastOptions{.series_dtype = series_dtype});
}

Shelf Shelf::cast_(
    ShelfCastTarget target,
    const ShelfCastOptions& options) const {
  const auto series_dtype = options.series_dtype;
  switch (target) {
    case ShelfCastTarget::Series: {
      if (kind() == ShelfKind::Series) {
        if (!series_dtype.has_value() || as_series().scalar_type() == *series_dtype) {
          return *this;
        }
        return Shelf(as_series().to(*series_dtype), validity_mask());
      }

      if (kind() == ShelfKind::Timeline) {
        const auto ticks = as_timeline().ticks();
        auto out = pluss::series::empty({static_cast<std::int64_t>(ticks.size())}, pluss::codem::ScalarType::Int64);
        if (!ticks.empty()) {
          std::memcpy(out.raw_data(), ticks.data(), ticks.size() * sizeof(std::int64_t));
        }
        if (series_dtype.has_value() && *series_dtype != pluss::codem::ScalarType::Int64) {
          out = out.to(*series_dtype);
        }
        return Shelf(out, validity_mask());
      }

      if (kind() == ShelfKind::Duration) {
        auto out = pluss::make_series(as_duration().host(), {size()},
                                      pluss::codem::ScalarType::Int64);
        if (series_dtype.has_value() && *series_dtype != pluss::codem::ScalarType::Int64) {
          out = out.to(*series_dtype);
        }
        return Shelf(std::move(out), validity_mask());
      }

      PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::cast(Series): unsupported source type");
      const auto n = size();
      const auto dt = series_dtype.value_or(pluss::codem::ScalarType::Float64);

      if (dt == pluss::codem::ScalarType::Bool) {
        auto out = pluss::series::zeros({n}, pluss::codem::ScalarType::Bool);
        auto* p = reinterpret_cast<bool*>(out.raw_data());
        std::vector<bool> parsed_valid(static_cast<std::size_t>(n), true);
        for (std::int64_t i = 0; i < n; ++i) {
          if (!is_valid(i)) {
            parsed_valid[static_cast<std::size_t>(i)] = false;
            p[i] = false;
            continue;
          }
          bool value = false;
          if (!parse_bool_like(as_note().at(i), value)) {
            parsed_valid[static_cast<std::size_t>(i)] = false;
            p[i] = false;
            continue;
          }
          p[i] = value;
        }
        return Shelf(out, optional_mask_from_valid(parsed_valid));
      }

      auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
      auto* p = reinterpret_cast<double*>(out.raw_data());
      std::vector<bool> parsed_valid(static_cast<std::size_t>(n), true);
      for (std::int64_t i = 0; i < n; ++i) {
        if (!is_valid(i)) {
          parsed_valid[static_cast<std::size_t>(i)] = false;
          p[i] = 0.0;
          continue;
        }
        double value = 0.0;
        if (!parse_double_exact(as_note().at(i), value)) {
          parsed_valid[static_cast<std::size_t>(i)] = false;
          p[i] = 0.0;
          continue;
        }
        p[i] = value;
      }
      if (dt != pluss::codem::ScalarType::Float64) {
        out = out.to(dt);
      }
      return Shelf(out, optional_mask_from_valid(parsed_valid));
    }
    case ShelfCastTarget::Note: {
      if (kind() == ShelfKind::Note) {
        return *this;
      }
      if (kind() == ShelfKind::Timeline) {
        return Shelf(as_timeline().to_note_iso(), validity_mask());
      }
      if (kind() == ShelfKind::Duration) {
        return Shelf(as_duration().to_note_iso(), validity_mask());
      }

      PLUSS_CHECK(kind() == ShelfKind::Series, "Shelf::cast(Note): unsupported source type");
      std::vector<std::string> values;
      values.reserve(static_cast<std::size_t>(size()));
      for (std::int64_t i = 0; i < size(); ++i) {
        values.emplace_back(shelf_scalar_string_at(*this, i));
      }
      return Shelf(make_utf8_note(values), validity_mask());
    }
    case ShelfCastTarget::Timeline: {
      if (kind() == ShelfKind::Timeline) {
        return *this;
      }
      PLUSS_CHECK(kind() != ShelfKind::Duration,
                  "Shelf::cast(Timeline): Duration is elapsed time, not an epoch timestamp");
      if (kind() == ShelfKind::Series) {
        PLUSS_CHECK(is_numeric_series_type(as_series()),
                    "Shelf::cast(Timeline): Series source must be numeric epoch-nanos or YYYYMMDD");
        const auto raw_f64 = as_series().to(pluss::codem::ScalarType::Float64);
        const auto platform = raw_f64.platform();

        pluss::Series active_mask =
            has_mask()
                ? validity_mask()->to(platform)
                : pluss::series::ones({size()}, pluss::codem::ScalarType::Bool).to(platform);

        const auto trunc = raw_f64.floor();
        const auto is_integral = raw_f64.eq(trunc);
        const auto in_yyyymmdd_range =
            raw_f64.ge(10000101.0).logical_and(raw_f64.le(99991231.0));
        const auto looks_like_yyyymmdd =
            is_integral.logical_and(in_yyyymmdd_range);
        const auto non_date_valid_rows =
            active_mask.logical_and(looks_like_yyyymmdd.logical_not());

        if (!non_date_valid_rows.any().item<bool>()) {
          const auto year = trunc.div(10000.0).floor().to(pluss::codem::ScalarType::Int64);
          const auto yyyymm = trunc.div(100.0).floor();
          const auto month =
              yyyymm.sub(year.to(pluss::codem::ScalarType::Float64).mul(100.0))
                  .to(pluss::codem::ScalarType::Int64);
          const auto day =
              trunc.sub(yyyymm.mul(100.0)).to(pluss::codem::ScalarType::Int64);

          auto out = pluss::timeline::from_ymd(year, month, day);
          const auto invalid_calendar_rows =
              active_mask.logical_and(out.isvalid().logical_not());
          PLUSS_CHECK(
              !invalid_calendar_rows.any().item<bool>(),
              "Shelf::cast(Timeline): invalid YYYYMMDD value(s)");
          return Shelf(std::move(out), validity_mask());
        }

        std::vector<std::int64_t> ticks(static_cast<std::size_t>(size()), 0);
        for (std::int64_t i = 0; i < size(); ++i) {
          double v = 0.0;
          const bool ok = extract_numeric_value(as_series(), i, v);
          PLUSS_CHECK(ok, "Shelf::cast(Timeline): failed numeric extraction from Series");
          ticks[static_cast<std::size_t>(i)] = static_cast<std::int64_t>(v);
        }
        const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(ticks.size())};
        auto out = pluss::codeh::ops_internal::timeline_from_epoch_nanos(
            std::span<const std::int64_t>(ticks.data(), ticks.size()),
            std::span<const std::int64_t>(shape.data(), shape.size()));
        return Shelf(out, validity_mask());
      }

      PLUSS_CHECK(kind() == ShelfKind::Note, "Shelf::cast(Timeline): unsupported source type");
      if (!options.format.empty() || options.invalid == ParseInvalid::Null) {
        return cast_note_to_timeline_(*this, options, "Shelf::cast(Timeline)");
      }
      std::vector<std::string> vals;
      vals.reserve(static_cast<std::size_t>(size()));
      for (std::int64_t i = 0; i < size(); ++i) {
        vals.emplace_back(as_note().at(i));
      }
      std::vector<std::string_view> views;
      views.reserve(vals.size());
      for (const auto& v : vals) {
        views.emplace_back(v);
      }
      const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(views.size())};
      auto out = pluss::codeh::ops_internal::timeline_from_utf8(
          std::span<const std::string_view>(views.data(), views.size()),
          std::span<const std::int64_t>(shape.data(), shape.size()));
      return Shelf(out, validity_mask());
    }
    case ShelfCastTarget::Duration: {
      if (kind() == ShelfKind::Duration) {
        return *this;
      }
      PLUSS_CHECK(options.format.empty(),
                  "Shelf::cast(Duration): format is not accepted; text must contain exact signed nanoseconds");
      if (kind() == ShelfKind::Series) {
        PLUSS_CHECK(as_series().scalar_type() == pluss::codem::ScalarType::Int64,
                    "Shelf::cast(Duration): Series source must have Int64 dtype");
        return Shelf(pluss::duration::nanos(as_series().items<std::int64_t>(), {size()}),
                      validity_mask());
      }

      PLUSS_CHECK(kind() == ShelfKind::Note,
                  "Shelf::cast(Duration): source must be an Int64 Series or decimal-nanosecond Note");
      std::vector<std::int64_t> nanos(static_cast<std::size_t>(size()), 0);
      auto valid = has_mask()
                       ? validity_mask()->host<bool>()
                       : std::vector<bool>(static_cast<std::size_t>(size()), true);
      for (std::int64_t i = 0; i < size(); ++i) {
        const auto pos = static_cast<std::size_t>(i);
        if (!valid[pos]) {
          continue;
        }
        const auto parsed = cast_duration_nanos_from_text_(as_note().at(i));
        if (parsed.has_value()) {
          nanos[pos] = *parsed;
          continue;
        }
        if (options.invalid == ParseInvalid::Null) {
          valid[pos] = false;
          continue;
        }
        PLUSS_FAIL("Shelf::cast(Duration): could not parse exact signed nanoseconds from '" +
                   std::string(as_note().at(i)) + "'");
      }
      return Shelf(pluss::duration::nanos(std::move(nanos), {size()}),
                    optional_mask_from_valid(valid));
    }
  }
  PLUSS_FAIL("Shelf::cast: unsupported target");
}

Shelf Shelf::astype(pluss::codem::ScalarType dtype) const {
  return cast_(ShelfCastTarget::Series, dtype);
}

TimeSeriesAccessor Shelf::ts() const {
  return TimeSeriesAccessor(*this);
}

TimeSeriesAccessor::TimeSeriesAccessor(Shelf base) : base_(std::move(base)) {}

namespace {

std::int64_t ts_duration_nanos_(std::string_view raw, std::string_view where) {
  auto first = raw.begin();
  auto last = raw.end();
  while (first != last && std::isspace(static_cast<unsigned char>(*first))) {
    ++first;
  }
  while (last != first && std::isspace(static_cast<unsigned char>(*(last - 1)))) {
    --last;
  }
  PLUSS_CHECK(first != last, std::string(where) + ": duration cannot be empty");

  std::int64_t value = 0;
  bool saw_digit = false;
  while (first != last && std::isdigit(static_cast<unsigned char>(*first))) {
    saw_digit = true;
    const auto digit = static_cast<std::int64_t>(*first - '0');
    PLUSS_CHECK(value <= (std::numeric_limits<std::int64_t>::max() - digit) / 10,
                std::string(where) + ": duration is too large");
    value = value * 10 + digit;
    ++first;
  }
  PLUSS_CHECK(saw_digit && value > 0, std::string(where) + ": duration must start with a positive integer");
  while (first != last && std::isspace(static_cast<unsigned char>(*first))) {
    ++first;
  }
  std::string unit(first, last);
  for (auto& ch : unit) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  PLUSS_CHECK(!unit.empty(), std::string(where) + ": duration unit is required, e.g. \"7D\", \"12H\", \"30min\"");

  std::int64_t multiplier = 0;
  if (unit == "ns" || unit == "nano" || unit == "nanos") {
    multiplier = 1;
  } else if (unit == "us" || unit == "micro" || unit == "micros") {
    multiplier = 1'000;
  } else if (unit == "ms" || unit == "milli" || unit == "millis") {
    multiplier = 1'000'000;
  } else if (unit == "s" || unit == "sec" || unit == "secs") {
    multiplier = 1'000'000'000;
  } else if (unit == "m" || unit == "min" || unit == "mins") {
    multiplier = 60LL * 1'000'000'000;
  } else if (unit == "h" || unit == "hr" || unit == "hrs") {
    multiplier = 60LL * 60LL * 1'000'000'000;
  } else if (unit == "d" || unit == "day" || unit == "days") {
    multiplier = 24LL * 60LL * 60LL * 1'000'000'000;
  } else if (unit == "w" || unit == "week" || unit == "weeks") {
    multiplier = 7LL * 24LL * 60LL * 60LL * 1'000'000'000;
  } else {
    PLUSS_FAIL(std::string(where) + ": unsupported duration unit '" + unit + "'");
  }
  PLUSS_CHECK(value <= std::numeric_limits<std::int64_t>::max() / multiplier,
              std::string(where) + ": duration is too large");
  return value * multiplier;
}

TimeWindowStatistic to_time_window_stat_(WindowStatistic statistic, std::string_view where) {
  switch (statistic) {
    case WindowStatistic::Sum:
      return TimeWindowStatistic::Sum;
    case WindowStatistic::Mean:
      return TimeWindowStatistic::Mean;
    case WindowStatistic::Var:
      return TimeWindowStatistic::Var;
    case WindowStatistic::Std:
      return TimeWindowStatistic::Std;
    default:
      PLUSS_FAIL(std::string(where) + ": supported time-window statistics are Sum, Mean, Var, and Std");
  }
}

TimeAxis ts_axis_to_index_(const Shelf& axis, std::string_view where) {
  PLUSS_CHECK(axis.defined(), std::string(where) + ": time axis is undefined");
  PLUSS_CHECK(axis.kind() == ShelfKind::Timeline,
              std::string(where) + ": time axis must be Timeline");
  return TimeAxis(axis);
}

pluss::Timeline::AsofDirection ts_asof_direction_(TsAlignMode mode) {
  switch (mode) {
    case TsAlignMode::Backward:
      return pluss::Timeline::AsofDirection::Backward;
    case TsAlignMode::Forward:
      return pluss::Timeline::AsofDirection::Forward;
    case TsAlignMode::Nearest:
      return pluss::Timeline::AsofDirection::Nearest;
    case TsAlignMode::Exact:
    default:
      return pluss::Timeline::AsofDirection::Backward;
  }
}

void ts_require_numeric_shelf_(const Shelf& value, std::string_view where) {
  PLUSS_CHECK(value.defined(), std::string(where) + ": values are undefined");
  PLUSS_CHECK(value.kind() == ShelfKind::Series && is_numeric_series_type(value.as_series()),
              std::string(where) + ": values must be numeric Series");
}

// The matching of one time axis against another, made once: rows[i] is the row of the source axis that the i-th instant of the target axis takes
// (-1 when it has none). It does not depend on the values, so a table with many columns computes it once and gathers every column through it.
detail::TsAlignPlan ts_make_align_plan_(const Shelf& left_axis,
                                        const Shelf& right_axis,
                                        TsAlignMode mode,
                                        std::string_view where,
                                        const pluss::Timeline::TimelineIndexAccessor* left_index = nullptr,
                                        const pluss::Timeline::TimelineIndexAccessor* right_index = nullptr) {
  const auto left_axis_ta = ts_axis_to_index_(left_axis, where);
  const auto right_axis_ta = ts_axis_to_index_(right_axis, where);
  const auto n_left = left_axis_ta.size();
  const auto n_right = right_axis_ta.size();
  detail::TsAlignPlan plan;
  plan.left_axis = left_axis;
  plan.n_left = n_left;
  plan.n_right = n_right;
  plan.exact = mode == TsAlignMode::Exact;
  if (plan.exact && n_right == 0) {
    return plan;
  }
  pluss::Series idx = pluss::series::undefined();
  if (mode == TsAlignMode::Exact) {
    // Each left instant takes the right row at the same instant; instants that repeat pair up in order of appearance (the k-th left
    // row of an instant takes the k-th right row of it). A flat table gives each right instant a group, and the right rows of a group
    // are laid out one after another, so no per-instant container is built.
    const auto left_ticks = left_axis_ta.timeline().epoch_nanos().host<std::int64_t>();
    const auto right_ticks = right_axis_ta.timeline().epoch_nanos().host<std::int64_t>();
    detail::KeyTable groups(static_cast<std::size_t>(n_right));
    std::vector<std::int64_t> group_of(static_cast<std::size_t>(n_right), -1);
    std::vector<std::int64_t> start;
    start.reserve(static_cast<std::size_t>(n_right) + 1);
    for (std::int64_t row = 0; row < n_right; ++row) {
      const auto tick = right_ticks[static_cast<std::size_t>(row)];
      if (tick == pluss::Timeline::kNaT) continue;
      bool added = false;
      const auto g = groups.find_or_add(static_cast<std::uint64_t>(tick), added);
      if (added) start.push_back(0);
      ++start[static_cast<std::size_t>(g)];
      group_of[static_cast<std::size_t>(row)] = g;
    }
    std::int64_t total = 0;
    for (auto& c : start) {
      const auto count = c;
      c = total;
      total += count;
    }
    start.push_back(total);
    std::vector<std::int64_t> laid(static_cast<std::size_t>(total));
    std::vector<std::int64_t> filled(start.size() - 1, 0);
    for (std::int64_t row = 0; row < n_right; ++row) {
      const auto g = group_of[static_cast<std::size_t>(row)];
      if (g < 0) continue;
      laid[static_cast<std::size_t>(start[static_cast<std::size_t>(g)] + filled[static_cast<std::size_t>(g)]++)] = row;
    }
    std::vector<std::int64_t> taken(filled.size(), 0);
    std::vector<std::int64_t> found(static_cast<std::size_t>(n_left), -1);
    for (std::int64_t i = 0; i < n_left; ++i) {
      const auto tick = left_ticks[static_cast<std::size_t>(i)];
      if (tick == pluss::Timeline::kNaT) continue;
      const auto g = groups.find(static_cast<std::uint64_t>(tick));
      if (g < 0) continue;
      const auto k = taken[static_cast<std::size_t>(g)]++;
      if (start[static_cast<std::size_t>(g)] + k < start[static_cast<std::size_t>(g) + 1]) {
        found[static_cast<std::size_t>(i)] = laid[static_cast<std::size_t>(start[static_cast<std::size_t>(g)] + k)];
      }
    }
    idx = pluss::make_series(found);
  } else if (n_right == 0) {
    idx = pluss::series::full({n_left}, -1.0, pluss::codem::ScalarType::Int64);
  } else {
    // join_asof's two-pointer merge assumes both sides are nondecreasing;
    // checked() validates that (throwing on an unsorted axis) instead of the
    // kernel silently producing wrong matches.
    const auto& ordered_left = left_index != nullptr ? *left_index : left_axis_ta.ordered();
    const auto& ordered_right = right_index != nullptr ? *right_index : right_axis_ta.ordered();
    idx = ordered_left.join_asof(ordered_right, ts_asof_direction_(mode), nullptr, true);
  }

  plan.rows = idx;
  return plan;
}

// One column gathered through a plan: each target instant takes the value of its matched row, and an instant with no match, or whose matched
// cell is missing, is missing.
Shelf ts_apply_align_plan_(const detail::TsAlignPlan& plan, const Shelf& right, std::string_view where) {
  ts_require_numeric_shelf_(right, where);
  const auto n_left = plan.n_left;
  const auto n_right = plan.n_right;
  const auto& left_axis = plan.left_axis;
  PLUSS_CHECK(right.size() == n_right,
              std::string(where) + ": right values and right time axis length mismatch");
  if (plan.exact && n_right == 0) {
    const auto platform = right.as_series().platform();
    return Shelf(pluss::series::full({n_left},
                              std::numeric_limits<double>::quiet_NaN(),
                              pluss::Config{}.with_dtype(pluss::codem::ScalarType::Float64).with_platform(platform)),
                  pluss::series::zeros({n_left}, pluss::codem::ScalarType::Bool, platform))
        .label().set(left_axis);
  }
  const auto& idx = plan.rows;
  auto valid = idx.ge(0.0);
  if (n_left == 0 || n_right == 0) {
    const auto platform = right.as_series().platform();
    return Shelf(pluss::series::full({n_left},
                              std::numeric_limits<double>::quiet_NaN(),
                              pluss::Config{}.with_dtype(pluss::codem::ScalarType::Float64).with_platform(platform)),
                  valid.to(platform));
  }

  const auto platform = right.as_series().platform();
  // A contiguous CPU column of doubles and CPU positions: each left cell is copied from its matching right cell in one pass.
  {
    const auto& source = right.as_series();
    pluss::Series rows = idx.is_cpu() && idx.scalar_type() == pluss::codem::ScalarType::Int64 ? idx.contiguous() : pluss::series::undefined();
    pluss::Series right_ok = pluss::series::undefined();
    bool shaped = rows.defined() && source.is_cpu() && source.is_contiguous() && source.dim() == 1 &&
                  source.scalar_type() == pluss::codem::ScalarType::Float64;
    if (shaped && detail::has_mask(right)) {
      right_ok = detail::validity_mask(right)->contiguous();
      shaped = right_ok.is_cpu();
    }
    if (shaped) {
      const auto* at = reinterpret_cast<const std::int64_t*>(rows.raw_data());
      const auto* x = reinterpret_cast<const double*>(source.raw_data());
      const bool* ok = right_ok.defined() ? reinterpret_cast<const bool*>(right_ok.raw_data()) : nullptr;
      auto values = pluss::series::empty({n_left}, pluss::codem::ScalarType::Float64);
      auto flags = pluss::series::empty({n_left}, pluss::codem::ScalarType::Bool);
      auto* y = reinterpret_cast<double*>(values.raw_data());
      auto* f = reinterpret_cast<bool*>(flags.raw_data());
      const double nan = std::numeric_limits<double>::quiet_NaN();
      for (std::int64_t i = 0; i < n_left; ++i) {
        const auto j = at[i];
        const bool good = j >= 0 && j < n_right && (ok == nullptr || ok[j]);
        y[i] = good ? x[j] : nan;
        f[i] = good;
      }
      return Shelf(values, flags).label().set(left_axis);
    }
  }
  const auto safe_idx = idx.to(pluss::codem::ScalarType::Float64)
                            .clamp(0.0, static_cast<double>(n_right - 1))
                            .to(pluss::codem::ScalarType::Int64)
                            .to(platform);
  const auto gathered = right.as_series().to(pluss::codem::ScalarType::Float64).index_select(0, safe_idx);
  auto gathered_valid = right.notnull().as_series().to(platform).index_select(0, safe_idx);
  auto out_valid = valid.to(platform).logical_and(gathered_valid);
  auto out = Shelf(gathered.masked_fill(out_valid.logical_not(), std::numeric_limits<double>::quiet_NaN()),
                    out_valid);
  return out.label().set(left_axis);
}

Shelf ts_align_right_to_left_(const Shelf& left,
                               const Shelf& right,
                               const Shelf& left_axis,
                               const Shelf& right_axis,
                               TsAlignMode mode,
                               std::string_view where,
                               const pluss::Timeline::TimelineIndexAccessor* left_index = nullptr,
                               const pluss::Timeline::TimelineIndexAccessor* right_index = nullptr) {
  ts_require_numeric_shelf_(left, where);
  ts_require_numeric_shelf_(right, where);
  const auto n_left = ts_axis_to_index_(left_axis, where).size();
  const auto n_right = ts_axis_to_index_(right_axis, where).size();
  PLUSS_CHECK(left.size() == n_left,
              std::string(where) + ": left values and left time axis length mismatch");
  PLUSS_CHECK(right.size() == n_right,
              std::string(where) + ": right values and right time axis length mismatch");
  return ts_apply_align_plan_(ts_make_align_plan_(left_axis, right_axis, mode, where, left_index, right_index), right, where);
}

std::string grouped_window_output_name_(detail::TsGroupedWindowAggOp op,
                                        std::string_view value_feature) {
  switch (op) {
    case detail::TsGroupedWindowAggOp::Sum:
      return "sum_" + std::string(value_feature);
    case detail::TsGroupedWindowAggOp::Mean:
      return "mean_" + std::string(value_feature);
    case detail::TsGroupedWindowAggOp::Min:
      return "min_" + std::string(value_feature);
    case detail::TsGroupedWindowAggOp::Max:
      return "max_" + std::string(value_feature);
    case detail::TsGroupedWindowAggOp::Count:
      return "count_" + std::string(value_feature);
  }
  PLUSS_FAIL("detail::grouped_window_aggregate: unsupported grouped window aggregate");
}

DataFrame::GroupOp grouped_window_group_op_(detail::TsGroupedWindowAggOp op) {
  switch (op) {
    case detail::TsGroupedWindowAggOp::Sum:
      return DataFrame::GroupOp::Sum;
    case detail::TsGroupedWindowAggOp::Mean:
      return DataFrame::GroupOp::Mean;
    case detail::TsGroupedWindowAggOp::Min:
      return DataFrame::GroupOp::Min;
    case detail::TsGroupedWindowAggOp::Max:
      return DataFrame::GroupOp::Max;
    case detail::TsGroupedWindowAggOp::Count:
      return DataFrame::GroupOp::Count;
  }
  PLUSS_FAIL("detail::grouped_window_aggregate: unsupported grouped window aggregate");
}

std::vector<std::string> default_group_names_(std::size_t count) {
  std::vector<std::string> out;
  out.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    out.push_back(count == 1 ? "group" : "group_" + std::to_string(i));
  }
  return out;
}

std::vector<std::string_view> grouped_window_key_views_(const std::vector<std::string>& keys) {
  std::vector<std::string_view> out;
  out.reserve(keys.size());
  for (const auto& key : keys) {
    out.push_back(key);
  }
  return out;
}

Shelf grouped_window_axis_shelf_(const Shelf& axis,
                                   std::string_view where) {
  PLUSS_CHECK(axis.defined(),
              std::string(where) + ": time axis is undefined");
  if (axis.kind() == ShelfKind::Timeline) {
    return axis.tl().epoch(TimeUnit::Nanos).cast({.series_dtype = ScalarType::Float64}).series();
  }
  PLUSS_CHECK(axis.kind() == ShelfKind::Series &&
                  axis.as_series().scalar_type() == ScalarType::Int64,
              std::string(where) +
                  ": time axis must be Timeline or Int64 epoch-nanos Series");
  return axis.cast({.series_dtype = ScalarType::Float64}).series();
}

void set_grouped_window_axis_(DataFrame& frame,
                              const Shelf& axis,
                              std::string_view output_feature,
                              std::string_view where) {
  PLUSS_CHECK(axis.size() == frame.ncases(),
              std::string(where) + ": time axis length must match DataFrame cases");
  frame.set_(output_feature,
             grouped_window_axis_shelf_(axis, where));
}

Shelf grouped_window_mask_(const Shelf& axis,
                            const Shelf& anchor,
                            std::int64_t duration_nanos,
                            WindowClosure closure) {
  const auto lower = anchor.sub(static_cast<double>(duration_nanos));
  switch (closure) {
    case WindowClosure::Right:
      return axis.gt(lower).land(axis.le(anchor));
    case WindowClosure::Left:
      return axis.ge(lower).land(axis.lt(anchor));
    case WindowClosure::Both:
      return axis.ge(lower).land(axis.le(anchor));
    case WindowClosure::Neither:
      return axis.gt(lower).land(axis.lt(anchor));
  }
  PLUSS_FAIL("detail::grouped_window_aggregate: unsupported closure");
}

// The rows of each group that lie in the window that ends at the latest time of that group, in one pass: the groups are read once, the latest time of
// each is found, and each row is tested against its group's window with the same arithmetic as the column operations. Nothing when the keys or the
// times have no such reading (missing cells, NaN).
std::optional<pluss::Series> grouped_window_fast_mask_(const std::vector<Shelf>& keys,
                                               const Shelf& axis_seconds,
                                               std::int64_t duration_nanos,
                                               WindowClosure closure) {
  const auto n = axis_seconds.size();
  if (n == 0 || axis_seconds.kind() != ShelfKind::Series) return std::nullopt;
  if (detail::has_mask(axis_seconds)) {
    // A mask that marks every time present (a time axis carries one) changes nothing; a missing time takes the general route.
    const auto present = detail::validity_mask(axis_seconds)->contiguous();
    if (!present.is_cpu() || !present.all().template item<bool>()) return std::nullopt;
  }
  for (const auto& key : keys) {
    if (detail::has_mask(key)) return std::nullopt;
  }
  const auto times = axis_seconds.as_series().contiguous();
  if (!times.is_cpu() || times.dim() != 1 || times.scalar_type() != ScalarType::Float64) return std::nullopt;
  const auto* t = reinterpret_cast<const double*>(times.raw_data());
  for (std::int64_t i = 0; i < n; ++i) {
    if (!(t[i] == t[i])) return std::nullopt;
  }
  const auto groups = detail::row_groups_of(keys, n);
  if (!groups) return std::nullopt;
  std::vector<double> latest(groups->first_rows.size(), -std::numeric_limits<double>::infinity());
  for (std::int64_t i = 0; i < n; ++i) {
    auto& at = latest[static_cast<std::size_t>(groups->code[static_cast<std::size_t>(i)])];
    if (t[i] > at) at = t[i];
  }
  auto mask = pluss::series::empty({n}, ScalarType::Bool);
  auto* m = reinterpret_cast<bool*>(mask.raw_data());
  const double width = static_cast<double>(duration_nanos);
  for (std::int64_t i = 0; i < n; ++i) {
    const double anchor = latest[static_cast<std::size_t>(groups->code[static_cast<std::size_t>(i)])];
    const double lower = anchor - width;
    switch (closure) {
      case WindowClosure::Right: m[i] = t[i] > lower && t[i] <= anchor; break;
      case WindowClosure::Left: m[i] = t[i] >= lower && t[i] < anchor; break;
      case WindowClosure::Both: m[i] = t[i] >= lower && t[i] <= anchor; break;
      case WindowClosure::Neither: m[i] = t[i] > lower && t[i] < anchor; break;
    }
  }
  return mask;
}

} // namespace

namespace detail {

DataFrame grouped_window_aggregate(const DataFrame& frame,
                                   const Shelf& axis,
                                   const TsGroup& groups,
                                   const Shelf* anchor,
                                   std::int64_t duration_nanos,
                                   WindowClosure closure,
                                   std::string_view value_feature,
                                   TsGroupedWindowAggOp op,
                                   std::string_view where) {
  PLUSS_CHECK(groups.defined(),
              std::string(where) + ": group keys are required");
  PLUSS_CHECK(groups.size() == frame.ncases(),
              std::string(where) + ": group length must match DataFrame cases");

  auto public_names = groups.names;
  if (public_names.empty()) {
    public_names = default_group_names_(groups.keys.size());
  }
  PLUSS_CHECK(public_names.size() == groups.keys.size(),
              std::string(where) + ": group names length must match group key count");

  auto working = frame;
  std::vector<std::string> internal_names;
  internal_names.reserve(groups.keys.size());
  for (std::size_t i = 0; i < groups.keys.size(); ++i) {
    const auto internal = "__ts_group_" + std::to_string(i) + "__";
    working.set_(internal, groups.keys[i]);
    internal_names.push_back(internal);
  }
  const auto key_views = grouped_window_key_views_(internal_names);

  // No anchor given: the window of each group ends at its latest time, read straight from the columns.
  if (anchor == nullptr || !anchor->defined()) {
    if (const auto fast = grouped_window_fast_mask_(groups.keys, grouped_window_axis_shelf_(axis, where), duration_nanos, closure)) {
      std::vector<std::string_view> needed = key_views;
      needed.push_back(value_feature);
      // The mask is a plain list of flags in the order of the cases, so it goes to the frame as flags, not as a column to be matched by label.
      const auto filtered = working.features(pluss::msharp::RangeView::Of<std::string_view>(needed)).filter(*fast);
      DataFrame fast_out = filtered.group({.dropnull = true})
                               .by(pluss::msharp::RangeView::Of<std::string_view>(key_views))
                               .agg({DataFrame::GroupSpec{
                                   grouped_window_output_name_(op, value_feature),
                                   std::string(value_feature),
                                   grouped_window_group_op_(op),
                               }});
      for (std::size_t i = 0; i < internal_names.size(); ++i) {
        if (internal_names[i] != public_names[i]) {
          fast_out.rename_(internal_names[i], public_names[i]);
        }
      }
      return fast_out;
    }
  }

  constexpr std::string_view time_axis_name = "__ts_window_time__";
  constexpr std::string_view anchor_axis_name = "__ts_window_anchor__";
  set_grouped_window_axis_(working, axis, time_axis_name, where);
  if (anchor != nullptr && anchor->defined()) {
    set_grouped_window_axis_(working, *anchor, anchor_axis_name, where);
  } else {
    const auto anchors = working.group({.dropnull = true})
                             .by(pluss::msharp::RangeView::Of<std::string_view>(key_views))
                             .agg({DataFrame::GroupSpec{
                                 std::string(anchor_axis_name),
                                 std::string(time_axis_name),
                                 DataFrame::GroupOp::Max,
                             }});
    working = working.unify(pluss::msharp::RangeView::Of<std::string_view>(key_views),
                            anchors,
                            pluss::msharp::RangeView::Of<std::string_view>(key_views),
                            "keep_left",
                            "_anchor",
                            "many_to_one");
  }

  const auto mask = grouped_window_mask_(working.features(std::string(time_axis_name)),
                                         working.features(std::string(anchor_axis_name)),
                                         duration_nanos,
                                         closure);
  const auto filtered = working.filter(mask);
  DataFrame out = filtered.group({.dropnull = true})
                      .by(pluss::msharp::RangeView::Of<std::string_view>(key_views))
                      .agg({DataFrame::GroupSpec{
                          grouped_window_output_name_(op, value_feature),
                          std::string(value_feature),
                          grouped_window_group_op_(op),
                      }});
  for (std::size_t i = 0; i < internal_names.size(); ++i) {
    if (internal_names[i] != public_names[i]) {
      out.rename_(internal_names[i], public_names[i]);
    }
  }
  return out;
}

} // namespace detail

// The time-series engine (pluss::subsp::stats::ts) writes NaN where an operation has no value to report: the first lag, a return with no
// previous observation, a gap. In a Shelf those positions are missing cells, so the engine's NaN markers become NULL here (a NaN VALUE in
// the input is treated the same way by the engine, which has no other way to say "no data").
Shelf ts_result_shelf_(const pluss::Series& result) {
  if (!result.dtype().is_floating()) {
    return Shelf(result);
  }
  const auto flagged = result.isnan();
  if (!flagged.any().template item<bool>()) {
    return Shelf(result);
  }
  return Shelf(result, flagged.logical_not());
}

// A contiguous CPU column of doubles shifted by `periods` (a positive shift looks back, a negative one ahead), in one pass: kind 0 is the
// shifted value, 1 the ratio to it minus one, 2 the log of the ratio. A cell with no source, a missing source or cell, a non-finite
// value, and (for the ratios) a zero or, for the log, non-positive base is missing. Returns false when the column is not that shape.
bool shifted_cells_(const pluss::Series& raw, const Shelf& base, std::int64_t periods, int kind, Shelf& result) {
  if (!raw.is_cpu() || !raw.is_contiguous() || raw.dim() != 1 || raw.scalar_type() != pluss::codem::ScalarType::Float64) return false;
  const auto n = raw.numel();
  const auto* x = reinterpret_cast<const double*>(raw.raw_data());
  pluss::Series valid_hold = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(base)) {
    valid_hold = detail::validity_mask(base)->contiguous();
    if (!valid_hold.is_cpu()) return false;
    ok = reinterpret_cast<const bool*>(valid_hold.raw_data());
  }
  auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
  auto flags = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
  auto* y = reinterpret_cast<double*>(out.raw_data());
  auto* f = reinterpret_cast<bool*>(flags.raw_data());
  const double nan = std::numeric_limits<double>::quiet_NaN();
  if (kind == 0) {
    // The shifted values are copied in one pass that also records which copied cells are present: not masked and not NaN.
    const auto shift = std::min<std::int64_t>(std::abs(periods), n);
    const auto kept = n - shift;
    const auto first = periods >= 0 ? shift : std::int64_t{0};
    const auto source = periods >= 0 ? std::int64_t{0} : shift;
    // Blocks small enough to stay in the cache: each is copied, then its flags are read from the copy, so the column is read once and the
    // loop does not store to and load from addresses that differ by a multiple of the page size (which slows it down by a factor of four).
    constexpr std::int64_t kBlock = 2048;
    for (std::int64_t at = 0; at < kept; at += kBlock) {
      const auto length = std::min(kBlock, kept - at);
      std::memcpy(y + first + at, x + source + at, static_cast<std::size_t>(length) * sizeof(double));
      const double* copied = y + first + at;
      bool* flag = f + first + at;
      if (ok == nullptr) {
        for (std::int64_t i = 0; i < length; ++i) flag[i] = copied[i] == copied[i];
      } else {
        const bool* seen = ok + source + at;
        for (std::int64_t i = 0; i < length; ++i) flag[i] = (copied[i] == copied[i]) & seen[i];
      }
    }
    for (std::int64_t i = 0; i < first; ++i) {
      y[i] = nan;
      f[i] = false;
    }
    for (std::int64_t i = first + kept; i < n; ++i) {
      y[i] = nan;
      f[i] = false;
    }
    result = Shelf(out, flags);
    return true;
  }
  bool all = true;
  for (std::int64_t i = 0; i < n; ++i) {
    const auto j = i - periods;
    bool good = j >= 0 && j < n && (ok == nullptr || ((kind == 0 || ok[i]) && ok[j]));
    double v = nan;
    if (good) {
      const double a = x[i], b = x[j];
      if (kind == 0) {
        v = b;
        good = b == b;
      } else {
        good = std::isfinite(a) && std::isfinite(b) && (kind == 1 ? b != 0.0 : (a > 0.0 && b > 0.0));
        if (good) v = kind == 1 ? a / b - 1.0 : std::log(a / b);
      }
    }
    y[i] = v;
    f[i] = good;
    all = all && good;
  }
  result = all ? Shelf(out) : Shelf(out, flags);
  return true;
}

// A contiguous CPU column of doubles with its gaps (masked cells and NaN) filled forward or backward from the nearest cell that is
// present, in one pass; a gap with nothing to fill from on that side stays missing. Returns false when the column is not that shape.
bool filled_gaps_(const pluss::Series& raw, const Shelf& base, bool forward, Shelf& result) {
  if (!raw.is_cpu() || !raw.is_contiguous() || raw.dim() != 1 || raw.scalar_type() != pluss::codem::ScalarType::Float64) return false;
  const auto n = raw.numel();
  const auto* x = reinterpret_cast<const double*>(raw.raw_data());
  pluss::Series valid_hold = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(base)) {
    valid_hold = detail::validity_mask(base)->contiguous();
    if (!valid_hold.is_cpu()) return false;
    ok = reinterpret_cast<const bool*>(valid_hold.raw_data());
  }
  auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
  auto flags = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
  auto* y = reinterpret_cast<double*>(out.raw_data());
  auto* f = reinterpret_cast<bool*>(flags.raw_data());
  const double nan = std::numeric_limits<double>::quiet_NaN();
  double carried = nan;
  bool have = false;
  bool all = true;
  for (std::int64_t step = 0; step < n; ++step) {
    const auto i = forward ? step : n - 1 - step;
    const bool present = x[i] == x[i] && (ok == nullptr || ok[i]);
    if (present) {
      carried = x[i];
      have = true;
    }
    y[i] = have ? carried : nan;
    f[i] = have;
    all = all && have;
  }
  result = all ? Shelf(out) : Shelf(out, flags);
  return true;
}

// A contiguous CPU column of doubles with each gap (a masked cell or a NaN) replaced by `value`, in one pass. Returns false when the column is not
// that shape, or when `value` is itself NaN (the gaps would stay missing, which the general route reports).
bool gaps_set_to_(const pluss::Series& raw, const Shelf& base, double value, Shelf& result) {
  if (!(value == value)) return false;
  if (!raw.is_cpu() || !raw.is_contiguous() || raw.dim() != 1 || raw.scalar_type() != pluss::codem::ScalarType::Float64) return false;
  const auto n = raw.numel();
  const auto* x = reinterpret_cast<const double*>(raw.raw_data());
  pluss::Series valid_hold = pluss::series::undefined();
  const bool* ok = nullptr;
  if (detail::has_mask(base)) {
    valid_hold = detail::validity_mask(base)->contiguous();
    if (!valid_hold.is_cpu()) return false;
    ok = reinterpret_cast<const bool*>(valid_hold.raw_data());
  }
  auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
  auto* y = reinterpret_cast<double*>(out.raw_data());
  pluss::mic::for_row_pieces(n, pluss::mic::row_pieces(n, 1), [&](std::int64_t begin, std::int64_t end) {
    for (std::int64_t i = begin; i < end; ++i) {
      y[i] = (x[i] == x[i] && (ok == nullptr || ok[i])) ? x[i] : value;
    }
  });
  result = Shelf(out);
  return true;
}

// The rolling z-score of a contiguous CPU column of doubles, from the rolling mean and the sample standard deviation of the window ending
// at each cell (cells that are missing are skipped, as in rolling()): a cell is missing when its mean or deviation is missing or not finite,
// the deviation is not above `epsilon`, or the cell is not finite. Returns false when the column is not that shape.
bool zscore_cells_(const Shelf& base, std::int64_t window, std::int64_t min_periods, double epsilon, Shelf& result) {
  const auto& raw = base.as_series();
  if (window <= 0 || min_periods <= 0 || min_periods > window || !(epsilon > 0.0)) return false;
  if (!raw.is_cpu() || !raw.is_contiguous() || raw.dim() != 1 || raw.scalar_type() != pluss::codem::ScalarType::Float64) return false;
  const auto n = raw.numel();
  const auto mean = base.ts().rolling(window, WindowStatistic::Mean, WindowOptions{.min_count = min_periods});
  const auto sd = base.ts().rolling(window, WindowStatistic::Std, WindowOptions{.min_count = min_periods});
  const auto mean_values = mean.as_series().contiguous();
  const auto sd_values = sd.as_series().contiguous();
  if (!mean_values.is_cpu() || !sd_values.is_cpu() || mean_values.numel() != n || sd_values.numel() != n) return false;
  const auto cells = [](const Shelf& shelf, pluss::Series& hold) -> const bool* {
    if (!detail::has_mask(shelf)) return nullptr;
    hold = detail::validity_mask(shelf)->contiguous();
    return hold.is_cpu() ? reinterpret_cast<const bool*>(hold.raw_data()) : nullptr;
  };
  pluss::Series hold_x = pluss::series::undefined(), hold_m = pluss::series::undefined(), hold_s = pluss::series::undefined();
  const bool* ok_x = cells(base, hold_x);
  const bool* ok_m = cells(mean, hold_m);
  const bool* ok_s = cells(sd, hold_s);
  if ((detail::has_mask(base) && ok_x == nullptr) || (detail::has_mask(mean) && ok_m == nullptr) ||
      (detail::has_mask(sd) && ok_s == nullptr)) {
    return false;
  }
  const auto* x = reinterpret_cast<const double*>(raw.raw_data());
  const auto* m = reinterpret_cast<const double*>(mean_values.raw_data());
  const auto* d = reinterpret_cast<const double*>(sd_values.raw_data());
  auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
  auto flags = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
  auto* y = reinterpret_cast<double*>(out.raw_data());
  auto* f = reinterpret_cast<bool*>(flags.raw_data());
  const double nan = std::numeric_limits<double>::quiet_NaN();
  bool all = true;
  for (std::int64_t i = 0; i < n; ++i) {
    const bool good = (ok_x == nullptr || ok_x[i]) && (ok_m == nullptr || ok_m[i]) && (ok_s == nullptr || ok_s[i]) &&
                      std::isfinite(x[i]) && std::isfinite(m[i]) && std::isfinite(d[i]) && std::fabs(d[i]) > epsilon;
    y[i] = good ? (x[i] - m[i]) / d[i] : nan;
    f[i] = good;
    all = all && good;
  }
  result = all ? Shelf(out) : Shelf(out, flags);
  return true;
}

const pluss::Series& TimeSeriesAccessor::series_payload_(const char* op) const {
  PLUSS_CHECK(base_.defined(), std::string("TimeSeriesAccessor::") + op + ": source Shelf is undefined");
  PLUSS_CHECK(base_.kind() == ShelfKind::Series, std::string("TimeSeriesAccessor::") + op + ": source must be Series");
  PLUSS_CHECK(is_numeric_series_type(base_.as_series()),
              std::string("TimeSeriesAccessor::") + op + ": source Series must be numeric");
  return base_.as_series();
}

// series_payload_() hands back the raw underlying Series, with no knowledge of
// base_'s own boolean validity mask. Methods that delegate straight to the
// pluss::subsp::stats::ts:: free functions (which only ever see a bare Series,
// never a Shelf) would otherwise silently treat an explicitly-masked-missing
// entry as real, valid data whenever its raw storage isn't itself NaN. This
// helper closes that gap: it bakes base_'s validity mask into the returned
// Series as real NaN at every invalid position (promoting to a floating dtype
// first if needed), so downstream missingness-propagation in those free
// functions — and the plain Shelf(Series) that wraps their result — sees
// exactly the same missing positions the source Shelf does.
pluss::Series TimeSeriesAccessor::masked_series_payload_(const char* op) const {
  const auto& raw = series_payload_(op);
  if (!detail::has_mask(base_)) {
    return raw;
  }
  const auto real_dtype = raw.dtype().is_floating()
                               ? raw.scalar_type()
                               : (raw.platform() == pluss::codem::Platform::MPS
                                      ? pluss::codem::ScalarType::Float32
                                      : pluss::codem::ScalarType::Float64);
  auto real = raw.to(real_dtype);
  auto mask = *detail::validity_mask(base_);
  if (mask.platform() != real.platform()) {
    mask = mask.to(real.platform());
  }
  return real.masked_fill(mask.logical_not(), std::numeric_limits<double>::quiet_NaN());
}

Shelf TimeSeriesAccessor::returns(std::int64_t periods) const {
  if (Shelf fast; periods != 0 && shifted_cells_(series_payload_("returns"), base_, periods, 1, fast)) return fast;
  return ts_result_shelf_(pluss::subsp::stats::ts::returns(masked_series_payload_("returns"), periods));
}

Shelf TimeSeriesAccessor::log_returns(std::int64_t periods) const {
  if (Shelf fast; periods != 0 && shifted_cells_(series_payload_("log_returns"), base_, periods, 2, fast)) return fast;
  return ts_result_shelf_(pluss::subsp::stats::ts::log_returns(masked_series_payload_("log_returns"), periods));
}

Shelf TimeSeriesAccessor::diff(std::int64_t periods) const {
  // A contiguous CPU column of doubles: the difference is taken in one pass, a missing cell making the cells that use it missing
  // (a NaN cell, as before, makes them NaN).
  if (const auto& raw = series_payload_("diff"); raw.is_cpu() && raw.is_contiguous() && raw.dim() == 1 &&
                                                  raw.scalar_type() == pluss::codem::ScalarType::Float64 && periods != 0) {
    const auto n = raw.numel();
    const auto* x = reinterpret_cast<const double*>(raw.raw_data());
    pluss::Series valid_hold = pluss::series::undefined();
    const bool* ok = nullptr;
    if (detail::has_mask(base_)) {
      valid_hold = detail::validity_mask(base_)->contiguous();
      if (valid_hold.is_cpu()) ok = reinterpret_cast<const bool*>(valid_hold.raw_data());
    }
    if (!detail::has_mask(base_) || ok != nullptr) {
      auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Float64);
      auto* y = reinterpret_cast<double*>(out.raw_data());
      const double nan = std::numeric_limits<double>::quiet_NaN();
      {
        // The cells that have a partner are one subtraction each, the others are NaN; a cell is present when its result is not NaN and, with a mask, neither cell is masked.
        // The subtraction and the flags are separate loops over blocks that stay in the cache, so each one vectorises.
        const auto shift = std::min<std::int64_t>(std::abs(periods), n);
        const auto first = periods >= 0 ? shift : std::int64_t{0};
        const auto kept = n - shift;
        const auto from = periods >= 0 ? std::int64_t{0} : shift;  // the cell the partner of the first kept cell is
        auto flags = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
        auto* f = reinterpret_cast<bool*>(flags.raw_data());
        for (std::int64_t i = 0; i < first; ++i) {
          y[i] = nan;
          f[i] = false;
        }
        for (std::int64_t i = first + kept; i < n; ++i) {
          y[i] = nan;
          f[i] = false;
        }
        constexpr std::int64_t kBlock = 2048;
        bool any_gap = shift > 0;
        for (std::int64_t at = 0; at < kept; at += kBlock) {
          const auto length = std::min(kBlock, kept - at);
          const double* now = x + first + at;
          const double* partner = x + from + at;
          double* result = y + first + at;
          bool* flag = f + first + at;
          for (std::int64_t i = 0; i < length; ++i) result[i] = now[i] - partner[i];
          bool clean = true;
          if (ok == nullptr) {
            for (std::int64_t i = 0; i < length; ++i) {
              flag[i] = result[i] == result[i];
              clean = clean & flag[i];
            }
          } else {
            const bool* seen_now = ok + first + at;
            const bool* seen_partner = ok + from + at;
            for (std::int64_t i = 0; i < length; ++i) {
              flag[i] = (result[i] == result[i]) & seen_now[i] & seen_partner[i];
              result[i] = flag[i] ? result[i] : nan;  // a cell that uses a masked cell reads as NaN
              clean = clean & flag[i];
            }
          }
          any_gap = any_gap || !clean;
        }
        return any_gap ? Shelf(out, flags) : Shelf(out);
      }
    }
  }
  return ts_result_shelf_(pluss::subsp::stats::ts::diff(masked_series_payload_("diff"), periods));
}

Shelf TimeSeriesAccessor::lag(std::int64_t periods) const {
  if (Shelf fast; shifted_cells_(series_payload_("lag"), base_, periods, 0, fast)) return fast;
  return ts_result_shelf_(pluss::subsp::stats::ts::lag(masked_series_payload_("lag"), periods));
}

Shelf TimeSeriesAccessor::lead(std::int64_t periods) const {
  if (Shelf fast; shifted_cells_(series_payload_("lead"), base_, -periods, 0, fast)) return fast;
  return ts_result_shelf_(pluss::subsp::stats::ts::lead(masked_series_payload_("lead"), periods));
}

Shelf TimeSeriesAccessor::rolling(
    std::int64_t window,
    WindowStatistic statistic,
    const WindowOptions& options) const {
  (void)series_payload_("rolling");
  return base_.moving(window, statistic, options);
}

Shelf TimeSeriesAccessor::rolling(
    const Shelf& axis,
    std::string_view duration,
    WindowStatistic statistic,
    const StatisticOptions& options,
    WindowClosure closure) const {
  (void)series_payload_("rolling");
  PLUSS_CHECK(axis.kind() == ShelfKind::Timeline,
              "TimeSeriesAccessor::rolling: axis must be Timeline");
  return base_.timed(axis,
                     ts_duration_nanos_(duration, "TimeSeriesAccessor::rolling"),
                     to_time_window_stat_(statistic, "TimeSeriesAccessor::rolling"),
                     options,
                     closure);
}

Shelf TimeSeriesAccessor::rolling(
    const Shelf& axis,
    const Shelf& groups,
    std::string_view duration,
    WindowStatistic statistic,
    const StatisticOptions& options,
    WindowClosure closure) const {
  (void)series_payload_("rolling");
  PLUSS_CHECK(axis.kind() == ShelfKind::Timeline,
              "TimeSeriesAccessor::rolling: axis must be Timeline");
  PLUSS_CHECK(groups.defined(),
              "TimeSeriesAccessor::rolling: groups are undefined");
  PLUSS_CHECK(groups.size() == base_.size(),
              "TimeSeriesAccessor::rolling: groups length must match values");

  Shelf cpu_groups = groups;
  if (groups.kind() == ShelfKind::Series &&
      groups.as_series().platform() != pluss::codem::Platform::CPU) {
    cpu_groups = Shelf(
        groups.as_series().to(pluss::codem::Platform::CPU),
        groups.validity_mask());
  }

  std::unordered_map<std::string, std::vector<std::int64_t>> rows_by_group;
  rows_by_group.reserve(static_cast<std::size_t>(base_.size()));
  for (std::int64_t row = 0; row < base_.size(); ++row) {
    const auto key =
        groups.is_valid(row)
            ? std::string("\1") + shelf_scalar_string_at(cpu_groups, row)
            : std::string(1, '\0');
    rows_by_group[key].push_back(row);
  }

  const auto platform = base_.as_series().platform();
  const auto dtype = platform == pluss::codem::Platform::CPU
                         ? pluss::codem::ScalarType::Float64
                         : pluss::codem::ScalarType::Float32;
  auto output = pluss::series::zeros({base_.size()}, dtype, platform);
  auto output_valid = pluss::series::zeros(
      {base_.size()}, pluss::codem::ScalarType::Bool, platform);

  for (const auto& [key, rows] : rows_by_group) {
    (void)key;
    const auto index = pluss::make_series(
        rows,
        {static_cast<std::int64_t>(rows.size())},
        Config{}.with_dtype(pluss::codem::ScalarType::Int64).with_platform(platform));
    const auto result = base_.take(rows).ts().rolling(
        axis.take(rows), duration, statistic, options, closure);
    output = output.index_copy(0, index, result.as_series().to(dtype));
    output_valid = output_valid.index_copy(
        0, index, result.notnull().as_series().to(platform));
  }

  return Shelf(output, output_valid).label().set(axis);
}

Shelf TimeSeriesAccessor::timed(
    const Shelf& axis,
    std::int64_t duration_nanos,
    TimeWindowStatistic statistic,
    const StatisticOptions& options,
    WindowClosure closure) const {
  (void)series_payload_("timed");
  return base_.timed(axis, duration_nanos, statistic, options, closure);
}

Shelf TimeSeriesAccessor::grouped(
    const Shelf& groups,
    std::int64_t window,
    WindowStatistic statistic,
    const WindowOptions& options) const {
  (void)series_payload_("grouped");
  return base_.grouped(groups, window, statistic, options);
}

Shelf TimeSeriesAccessor::expanding(
    WindowStatistic statistic,
    const StatisticOptions& options) const {
  (void)series_payload_("expanding");
  return base_.growing(statistic, options);
}

Shelf TimeSeriesAccessor::ewm(
    double alpha,
    WindowStatistic statistic,
    bool adjusted,
    bool bias_corrected,
    std::int64_t min_count,
    bool ignore_nulls) const {
  (void)series_payload_("ewm");
  return base_.decay(alpha, statistic, adjusted, bias_corrected, min_count, ignore_nulls);
}

Shelf TimeSeriesAccessor::zscore_rolling(std::int64_t window, std::int64_t min_periods, double epsilon) const {
  if (Shelf fast; zscore_cells_((void(series_payload_("zscore_rolling")), base_), window, min_periods, epsilon, fast)) return fast;
  return ts_result_shelf_(pluss::subsp::stats::ts::zscore_rolling(
      masked_series_payload_("zscore_rolling"), window, min_periods, epsilon));
}

Shelf TimeSeriesAccessor::fill_gaps(pluss::subsp::stats::ts::GapFillMode mode, std::optional<double> constant) const {
  if (mode == pluss::subsp::stats::ts::GapFillMode::Forward || mode == pluss::subsp::stats::ts::GapFillMode::Backward) {
    if (Shelf fast; filled_gaps_(series_payload_("fill_gaps"), base_, mode == pluss::subsp::stats::ts::GapFillMode::Forward, fast)) return fast;
  }
  if (mode == pluss::subsp::stats::ts::GapFillMode::Zero || (mode == pluss::subsp::stats::ts::GapFillMode::Constant && constant.has_value())) {
    if (Shelf fast; gaps_set_to_(series_payload_("fill_gaps"), base_, mode == pluss::subsp::stats::ts::GapFillMode::Zero ? 0.0 : *constant, fast)) return fast;
  }
  return ts_result_shelf_(pluss::subsp::stats::ts::fill_gaps(masked_series_payload_("fill_gaps"), mode, constant));
}

Shelf TimeSeriesAccessor::sort(const Shelf& axis,
                                bool ascending,
                                bool nulls_last) const {
  (void)series_payload_("sort");
  PLUSS_CHECK(axis.size() == base_.size(),
              "TimeSeriesAccessor::sort: axis length must match values");
  PLUSS_CHECK(axis.kind() == ShelfKind::Timeline,
              "TimeSeriesAccessor::sort: axis must be Timeline");
  return base_.label().set(axis).label().sort(ascending, nulls_last);
}

Shelf TimeSeriesAccessor::align_to(const Shelf& source_axis,
                                    const Shelf& target_axis,
                                    TsAlignMode mode) const {
  const auto& source = series_payload_("align_to");
  const auto target_axis_ta = ts_axis_to_index_(target_axis, "TimeSeriesAccessor::align_to");
  const auto platform = source.platform();
  auto target_values = Shelf(
      pluss::series::zeros({target_axis_ta.size()}, pluss::codem::ScalarType::Float64, platform));
  return ts_align_right_to_left_(
      target_values, base_, target_axis, source_axis, mode, "TimeSeriesAccessor::align_to");
}

Shelf TimeSeriesAccessor::align_index_(
    const Shelf& other,
    const Shelf& left_axis,
    const Shelf& right_axis,
    TsAlignMode mode,
    const pluss::Timeline::TimelineIndexAccessor* left_index,
    const pluss::Timeline::TimelineIndexAccessor* right_index) const {
  return ts_align_right_to_left_(base_, other, left_axis, right_axis, mode,
                                 "DataFrameTsAccessor::binary", left_index,
                                 right_index);
}

Shelf TimeSeriesAccessor::align_to(const Shelf& source_axis,
                                    const Shelf& target_axis,
                                    TsAlignMode mode,
                                    pluss::subsp::stats::ts::GapFillMode fill_mode,
                                    std::optional<double> constant) const {
  return align_to(source_axis, target_axis, mode).ts().fill_gaps(fill_mode, constant);
}

DataFrame TimeSeriesAccessor::lag_block(pluss::msharp::RangeView::Int lags) const {
  PLUSS_CHECK(lags.size() > 0, "TimeSeriesAccessor::lag_block: expected at least one lag");
  const auto series = masked_series_payload_("lag_block");
  std::vector<std::pair<std::string, Shelf>> out;
  out.reserve(lags.size());
  for (const auto lag : lags) {
    out.emplace_back("lag" + std::to_string(lag), ts_result_shelf_(pluss::subsp::stats::ts::lag(series, lag)));
  }
  return DataFrame(std::move(out), base_.caselbl());
}

DataFrame TimeSeriesAccessor::rolling_block(pluss::msharp::RangeView::Int windows,
                                            const TsRollingBlockOptions& options) const {
  PLUSS_CHECK(windows.size() > 0, "TimeSeriesAccessor::rolling_block: expected at least one window");
  const auto series = masked_series_payload_("rolling_block");
  // ts_result_shelf_ reads NaN as "no result". A window holding one value has a result, NaN (0/0), so keep it present.
  const auto spread = [&](const pluss::Series& rolled, std::int64_t window) {
    const Shelf result = ts_result_shelf_(rolled);
    const Shelf counted =
        base_.ts().rolling(window, WindowStatistic::Var, WindowOptions{.min_count = options.min_periods});
    const auto undefined_spread = counted.notnull().as_series().logical_and(counted.as_series().isnan());
    return Shelf(result.as_series(), result.notnull().as_series().logical_or(undefined_spread));
  };
  std::vector<std::pair<std::string, Shelf>> out;
  for (const auto w : windows) {
    if (options.include_mean) {
      out.emplace_back("roll_mean_w" + std::to_string(w),
                       ts_result_shelf_(pluss::subsp::stats::ts::rolling_mean(series, w, options.min_periods)));
    }
    if (options.include_std) {
      out.emplace_back("roll_std_w" + std::to_string(w),
                       spread(pluss::subsp::stats::ts::rolling_std(series, w, options.min_periods), w));
    }
    if (options.include_min) {
      out.emplace_back("roll_min_w" + std::to_string(w),
                       ts_result_shelf_(pluss::subsp::stats::ts::rolling_min(series, w, options.min_periods)));
    }
    if (options.include_max) {
      out.emplace_back("roll_max_w" + std::to_string(w),
                       ts_result_shelf_(pluss::subsp::stats::ts::rolling_max(series, w, options.min_periods)));
    }
    if (options.include_sum) {
      out.emplace_back("roll_sum_w" + std::to_string(w),
                       ts_result_shelf_(pluss::subsp::stats::ts::rolling_sum(series, w, options.min_periods)));
    }
    if (options.include_var) {
      out.emplace_back("roll_var_w" + std::to_string(w),
                       spread(pluss::subsp::stats::ts::rolling_var(series, w, options.min_periods), w));
    }
  }
  return DataFrame(std::move(out), base_.caselbl());
}

TimeSeriesResampler TimeSeriesAccessor::resample(const Shelf& axis,
                                                 std::string_view freq,
                                                 std::int64_t step) const {
  return TimeSeriesResampler(
      base_,
      axis,
      pluss::Timeline::ResampleOptions{.freq = std::string(freq), .step = step});
}

TimeSeriesResampler TimeSeriesAccessor::resample(
    const Shelf& axis,
    const pluss::Timeline::ResampleOptions& options) const {
  (void)series_payload_("resample");
  return TimeSeriesResampler(base_, axis, options);
}

namespace {

std::string_view time_series_resample_op_key_(pluss::subsp::stats::ts::ResampleOp op) {
  using ResampleOp = pluss::subsp::stats::ts::ResampleOp;
  switch (op) {
    case ResampleOp::Mean:
      return "mean";
    case ResampleOp::Sum:
      return "sum";
    case ResampleOp::Min:
      return "min";
    case ResampleOp::Max:
      return "max";
    case ResampleOp::First:
      return "first";
    case ResampleOp::Last:
      return "last";
    case ResampleOp::Count:
      return "count";
  }
  PLUSS_FAIL("TimeSeriesAccessor::resample: unsupported ResampleOp");
}

}  // namespace

TimeSeriesResampler::TimeSeriesResampler(Shelf base,
                                         Shelf axis,
                                         pluss::Timeline::ResampleOptions options)
    : base_(std::move(base)),
      axis_(std::move(axis)),
      options_(std::move(options)) {
  PLUSS_CHECK(base_.defined(), "TimeSeriesResampler: source Shelf is undefined");
  PLUSS_CHECK(base_.kind() == ShelfKind::Series && is_numeric_series_type(base_.as_series()),
              "TimeSeriesResampler: source Shelf must be a numeric Series");
  PLUSS_CHECK(axis_.defined(), "TimeSeriesResampler: axis Shelf is undefined");
  PLUSS_CHECK(axis_.kind() == ShelfKind::Timeline,
              "TimeSeriesResampler: axis must be Timeline");
  PLUSS_CHECK(axis_.size() == base_.size(),
              "TimeSeriesResampler: axis length must match source Shelf");
  PLUSS_CHECK(!options_.freq.empty(), "TimeSeriesResampler: freq cannot be empty");
  PLUSS_CHECK(options_.step > 0, "TimeSeriesResampler: step must be positive");
}

Shelf TimeSeriesResampler::aggregate_(pluss::subsp::stats::ts::ResampleOp op) const {
  auto resampled = base_.ts().resample(axis_, options_, op);
  return resampled.values.label().set(resampled.labels);
}

Shelf TimeSeriesResampler::mean() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::Mean);
}

Shelf TimeSeriesResampler::sum() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::Sum);
}

Shelf TimeSeriesResampler::min() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::Min);
}

Shelf TimeSeriesResampler::max() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::Max);
}

Shelf TimeSeriesResampler::first() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::First);
}

Shelf TimeSeriesResampler::last() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::Last);
}

Shelf TimeSeriesResampler::count() const {
  return aggregate_(pluss::subsp::stats::ts::ResampleOp::Count);
}

Shelf TimeSeriesResampler::asfreq(std::optional<double> fill_value) const {
  const auto axis_ta = ts_axis_to_index_(axis_, "TimeSeriesResampler::asfreq");
  const auto target_axis = Shelf(axis_ta.ordered().resample_bins(options_).labels);
  auto out = base_.ts().align_to(axis_, target_axis, TsAlignMode::Exact);
  if (!fill_value.has_value()) {
    return out;
  }
  const auto target_axis_ta = ts_axis_to_index_(target_axis, "TimeSeriesResampler::asfreq");
  const auto n_source = axis_ta.size();
  const auto n_target = target_axis_ta.size();
  Series idx = pluss::series::full({n_target}, -1.0, ScalarType::Int64);
  if (n_source > 0 && n_target > 0) {
    // join_asof's two-pointer merge assumes nondecreasing ticks on both
    // sides; checked() validates that instead of trusting it silently.
    idx = target_axis_ta.ordered().join_asof(axis_ta.ordered(), pluss::Timeline::AsofDirection::Backward, nullptr, true);
  }
  auto exact = pluss::series::zeros({n_target}, pluss::codem::ScalarType::Bool);
  if (n_source > 0 && n_target > 0) {
    const Series valid = idx.ge(0.0);
    const Series source_ticks = axis_ta.timeline().epoch_nanos().reshape({n_source});
    const Series target_ticks = target_axis_ta.timeline().epoch_nanos().reshape({n_target});
    const Series safe_idx = idx.to(ScalarType::Float64).clamp(0.0, static_cast<double>(n_source - 1)).to(ScalarType::Int64);
    const Series gathered_ticks = source_ticks.index_select(0, safe_idx);
    exact = valid.logical_and(gathered_ticks.eq(target_ticks));
  }
  return Shelf(pluss::series::where(exact.logical_not(), *fill_value, out.as_series())).label().set(target_axis);
}

Shelf TimeSeriesResampler::ffill() const {
  const auto target_axis = Shelf(ts_axis_to_index_(axis_, "TimeSeriesResampler::ffill").ordered().resample_bins(options_).labels);
  return base_.ts().align_to(axis_, target_axis, TsAlignMode::Backward);
}

Shelf TimeSeriesResampler::bfill() const {
  const auto target_axis = Shelf(ts_axis_to_index_(axis_, "TimeSeriesResampler::bfill").ordered().resample_bins(options_).labels);
  return base_.ts().align_to(axis_, target_axis, TsAlignMode::Forward);
}

Shelf TimeSeriesResampler::nearest() const {
  const auto target_axis = Shelf(ts_axis_to_index_(axis_, "TimeSeriesResampler::nearest").ordered().resample_bins(options_).labels);
  return base_.ts().align_to(axis_, target_axis, TsAlignMode::Nearest);
}

TimeSeriesResample TimeSeriesAccessor::resample(const Shelf& axis,
                                                std::string_view freq,
                                                pluss::subsp::stats::ts::ResampleOp op,
                                                std::int64_t step) const {
  return resample(axis,
                  pluss::Timeline::ResampleOptions{.freq = std::string(freq), .step = step},
                  op);
}

TimeSeriesResample TimeSeriesAccessor::resample(
    const Shelf& axis,
    const pluss::Timeline::ResampleOptions& options,
    pluss::subsp::stats::ts::ResampleOp op) const {
  PLUSS_CHECK(axis.defined(), "TimeSeriesAccessor::resample: axis Shelf is undefined");
  PLUSS_CHECK(axis.kind() == ShelfKind::Timeline,
              "TimeSeriesAccessor::resample: axis must be Timeline");
  const auto axis_ta = TimeAxis(axis);
  return resample_index_(axis_ta.ordered(), options, op);
}

TimeSeriesResample TimeSeriesAccessor::resample_index_(
    const pluss::Timeline::TimelineIndexAccessor& time_index,
    const pluss::Timeline::ResampleOptions& options,
    pluss::subsp::stats::ts::ResampleOp op) const {
  const auto bins = time_index.resample_bins(options);
  const auto observed = [&] {
    return time_index.resample_sum(base_.notnull().as_series().to(pluss::codem::ScalarType::Int64), options);
  };
  // Sum and mean skip the missing cells, as every other aggregate does: a missing cell adds nothing to a bucket's sum
  // and is not counted in its mean; a bucket with nothing observed sums to 0 and has no mean.
  const auto skipped_sum = [&] {
    const auto payload = masked_series_payload_("resample");
    return time_index.resample_sum(payload.masked_fill(base_.isnull().as_series(), 0.0), options);
  };
  pluss::codem::Series values;
  switch (op) {
    case pluss::subsp::stats::ts::ResampleOp::Count: values = observed(); break;
    case pluss::subsp::stats::ts::ResampleOp::Sum: values = skipped_sum(); break;
    case pluss::subsp::stats::ts::ResampleOp::Mean:
      values = skipped_sum().to(pluss::codem::ScalarType::Float64).div(observed().to(pluss::codem::ScalarType::Float64));
      break;
    default:
      values = time_index.resample_agg(masked_series_payload_("resample"), options, time_series_resample_op_key_(op));
  }
  return TimeSeriesResample{
      .labels = Shelf(bins.labels),
      .values = Shelf(values),
  };
}

Shelf TimeSeriesAccessor::add(const Shelf& other,
                               const Shelf& left_axis,
                               const Shelf& right_axis,
                               TsAlignMode mode) const {
  (void)series_payload_("add");
  return base_.add(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::add"));
}

Shelf TimeSeriesAccessor::sub(const Shelf& other,
                               const Shelf& left_axis,
                               const Shelf& right_axis,
                               TsAlignMode mode) const {
  (void)series_payload_("sub");
  return base_.sub(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::sub"));
}

Shelf TimeSeriesAccessor::mul(const Shelf& other,
                               const Shelf& left_axis,
                               const Shelf& right_axis,
                               TsAlignMode mode) const {
  (void)series_payload_("mul");
  return base_.mul(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::mul"));
}

Shelf TimeSeriesAccessor::div(const Shelf& other,
                               const Shelf& left_axis,
                               const Shelf& right_axis,
                               TsAlignMode mode) const {
  (void)series_payload_("div");
  return base_.div(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::div"));
}

Shelf TimeSeriesAccessor::eq(const Shelf& other,
                              const Shelf& left_axis,
                              const Shelf& right_axis,
                              TsAlignMode mode) const {
  (void)series_payload_("eq");
  return base_.eq(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::eq"));
}

Shelf TimeSeriesAccessor::ne(const Shelf& other,
                              const Shelf& left_axis,
                              const Shelf& right_axis,
                              TsAlignMode mode) const {
  (void)series_payload_("ne");
  return base_.ne(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::ne"));
}

Shelf TimeSeriesAccessor::lt(const Shelf& other,
                              const Shelf& left_axis,
                              const Shelf& right_axis,
                              TsAlignMode mode) const {
  (void)series_payload_("lt");
  return base_.lt(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::lt"));
}

Shelf TimeSeriesAccessor::le(const Shelf& other,
                              const Shelf& left_axis,
                              const Shelf& right_axis,
                              TsAlignMode mode) const {
  (void)series_payload_("le");
  return base_.le(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::le"));
}

Shelf TimeSeriesAccessor::gt(const Shelf& other,
                              const Shelf& left_axis,
                              const Shelf& right_axis,
                              TsAlignMode mode) const {
  (void)series_payload_("gt");
  return base_.gt(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::gt"));
}

Shelf TimeSeriesAccessor::ge(const Shelf& other,
                              const Shelf& left_axis,
                              const Shelf& right_axis,
                              TsAlignMode mode) const {
  (void)series_payload_("ge");
  return base_.ge(ts_align_right_to_left_(base_, other, left_axis, right_axis, mode, "TimeSeriesAccessor::ge"));
}

DataFrame TimeSeriesAccessor::calendar(const Shelf& axis) const {
  PLUSS_CHECK(axis.defined(), "TimeSeriesAccessor::calendar: axis Shelf is undefined");
  PLUSS_CHECK(axis.kind() == ShelfKind::Timeline,
              "TimeSeriesAccessor::calendar: axis must be Timeline");
  std::vector<std::pair<std::string, Shelf>> out;
  out.reserve(5);
  out.emplace_back("axis_year", axis.year());
  out.emplace_back("axis_month", axis.month());
  out.emplace_back("axis_day", axis.day());
  out.emplace_back("axis_hour", axis.hour());
  out.emplace_back("axis_weekday", axis.tl().weekday_name());
  return DataFrame(std::move(out), axis);
}

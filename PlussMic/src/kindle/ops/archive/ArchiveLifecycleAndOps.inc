namespace {

std::int64_t normalize_index(std::int64_t idx, std::int64_t size) {
  std::int64_t out = idx;
  if (out < 0) {
    out += size;
  }
  PLUSS_CHECK(out >= 0 && out < size, "Archive: index out of bounds");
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

std::int64_t find_note_label(const Stream& labels, std::string_view key) {
  const auto note = labels.to_shelf().cast().note().as_note();
  for (std::int64_t i = 0; i < labels.size(); ++i) {
    if (note.at(i) == key) {
      return i;
    }
  }
  return -1;
}

std::int64_t find_int_label(const Stream& labels, std::int64_t key) {
  const auto shelf = labels.to_shelf();
  PLUSS_CHECK(shelf.kind() == pluss::table::ShelfKind::Series,
              "Archive::loc(int64): depth labels must be numeric Series");
  const auto values = shelf.as_series().host<std::int64_t>();
  for (std::int64_t i = 0; i < labels.size(); ++i) {
    if (values[static_cast<std::size_t>(i)] == key) {
      return i;
    }
  }
  return -1;
}

std::int64_t find_timeline_label(const Stream& labels, const pluss::Timeline& key) {
  PLUSS_CHECK(key.defined(), "Archive::loc(Timeline): key is undefined");
  PLUSS_CHECK(key.numel() == 1, "Archive::loc(Timeline): key must be scalar Timeline");
  const auto keys = labels.to_shelf().cast().timeline().as_timeline().ticks();
  const auto want = key.ticks();
  for (std::int64_t i = 0; i < labels.size(); ++i) {
    if (keys[static_cast<std::size_t>(i)] == want[0]) {
      return i;
    }
  }
  return -1;
}

std::string label_string_at(const Stream& labels, std::int64_t i) {
  const auto note = labels.to_shelf().cast().note().as_note();
  return std::string(note.at(i));
}

} // namespace

Archive::Archive() = default;
Archive::Archive(std::vector<Catalog> catalogs, std::optional<Stream> depth_labels)
    : impl_(pluss::msharp::make_intrusive<detail::ArchiveImpl>(std::move(catalogs), std::move(depth_labels))) {}
Archive::Archive(const Archive& other) = default;
Archive::Archive(Archive&& other) noexcept = default;
Archive& Archive::operator=(const Archive& other) = default;
Archive& Archive::operator=(Archive&& other) noexcept = default;
Archive::~Archive() = default;

Archive::Archive(pluss::msharp::intrusive_ptr<detail::ArchiveImpl> impl) : impl_(std::move(impl)) {}

bool Archive::defined() const noexcept { return static_cast<bool>(impl_); }
bool Archive::unique() const noexcept { return defined() && impl_.use_count() == 1; }

std::int64_t Archive::depth() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  return static_cast<std::int64_t>(impl_ref_().catalogs_.size());
}

std::int64_t Archive::size() const {
  return depth();
}

std::int64_t Archive::nkeys() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  if (impl_ref_().catalogs_.empty()) return 0;
  const auto n = impl_ref_().catalogs_.front().nkeys();
  for (const auto& catalog : impl_ref_().catalogs_) {
    PLUSS_CHECK(catalog.nkeys() == n, "Archive::nkeys: catalogs have different key counts");
  }
  return n;
}

std::int64_t Archive::minkeys() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  if (impl_ref_().catalogs_.empty()) return 0;
  auto out = impl_ref_().catalogs_.front().nkeys();
  for (const auto& catalog : impl_ref_().catalogs_) {
    out = std::min(out, catalog.nkeys());
  }
  return out;
}

std::int64_t Archive::maxkeys() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  if (impl_ref_().catalogs_.empty()) return 0;
  auto out = impl_ref_().catalogs_.front().nkeys();
  for (const auto& catalog : impl_ref_().catalogs_) {
    out = std::max(out, catalog.nkeys());
  }
  return out;
}

std::int64_t Archive::nrecords() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  if (impl_ref_().catalogs_.empty()) return 0;
  const auto n = impl_ref_().catalogs_.front().nentries();
  for (const auto& catalog : impl_ref_().catalogs_) {
    PLUSS_CHECK(catalog.nentries() == n, "Archive::nrecords: catalogs have different record counts");
  }
  return n;
}

std::int64_t Archive::minrecords() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  if (impl_ref_().catalogs_.empty()) return 0;
  auto out = impl_ref_().catalogs_.front().minentries();
  for (const auto& catalog : impl_ref_().catalogs_) {
    out = std::min(out, catalog.minentries());
  }
  return out;
}

std::int64_t Archive::maxrecords() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  if (impl_ref_().catalogs_.empty()) return 0;
  auto out = impl_ref_().catalogs_.front().maxentries();
  for (const auto& catalog : impl_ref_().catalogs_) {
    out = std::max(out, catalog.maxentries());
  }
  return out;
}

std::tuple<std::int64_t, std::int64_t, std::int64_t> Archive::shape() const {
  return {depth(), maxrecords(), maxkeys()};
}

bool Archive::empty() const { return depth() == 0; }

Catalog Archive::catalog(std::int64_t i) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  const auto idx = normalize_index(i, depth());
  return impl_ref_().catalogs_[static_cast<std::size_t>(idx)];
}

Catalog Archive::dloc(std::int64_t i) const {
  return catalog(i);
}

Catalog Archive::loc(std::string_view label) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  PLUSS_CHECK(impl_ref_().depth_labels_.has_value(), "Archive::loc(string): depth labels are not set");
  const auto pos = find_note_label(*impl_ref_().depth_labels_, label);
  PLUSS_CHECK(pos >= 0, "Archive::loc(string): label not found");
  return impl_ref_().catalogs_[static_cast<std::size_t>(pos)];
}

Catalog Archive::loc(std::int64_t label) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  PLUSS_CHECK(impl_ref_().depth_labels_.has_value(), "Archive::loc(int64): depth labels are not set");
  const auto pos = find_int_label(*impl_ref_().depth_labels_, label);
  PLUSS_CHECK(pos >= 0, "Archive::loc(int64): label not found");
  return impl_ref_().catalogs_[static_cast<std::size_t>(pos)];
}

Catalog Archive::loc(const pluss::Timeline& label) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  PLUSS_CHECK(impl_ref_().depth_labels_.has_value(), "Archive::loc(Timeline): depth labels are not set");
  const auto pos = find_timeline_label(*impl_ref_().depth_labels_, label);
  PLUSS_CHECK(pos >= 0, "Archive::loc(Timeline): label not found");
  return impl_ref_().catalogs_[static_cast<std::size_t>(pos)];
}

const std::vector<Catalog>& Archive::catalogs() const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  return impl_ref_().catalogs_;
}

Archive Archive::head(std::int64_t n) const {
  const auto clipped = std::clamp<std::int64_t>(n, 0, depth());
  return slice_depth(0, clipped);
}

Archive Archive::tail(std::int64_t n) const {
  const auto clipped = std::clamp<std::int64_t>(n, 0, depth());
  return slice_depth(depth() - clipped, depth());
}

Archive Archive::slice_depth(std::int64_t start, std::int64_t stop) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  const auto [s, e] = normalize_slice(start, stop, depth());
  std::vector<Catalog> out;
  out.reserve(static_cast<std::size_t>(e - s));
  for (std::int64_t i = s; i < e; ++i) {
    out.push_back(impl_ref_().catalogs_[static_cast<std::size_t>(i)]);
  }

  std::optional<Stream> out_labels = std::nullopt;
  if (impl_ref_().depth_labels_.has_value()) {
    out_labels = impl_ref_().depth_labels_->slice(s, e);
  }
  return Archive(std::move(out), std::move(out_labels));
}

Archive Archive::map_catalogs(const std::function<Catalog(const Catalog&)>& fn) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  PLUSS_CHECK(static_cast<bool>(fn), "Archive::map_catalogs: mapper function is empty");
  std::vector<Catalog> out;
  out.reserve(impl_ref_().catalogs_.size());
  for (const auto& c : impl_ref_().catalogs_) {
    out.push_back(fn(c));
  }
  return Archive(std::move(out), impl_ref_().depth_labels_);
}

Archive Archive::delegate_(const std::function<Catalog(const Catalog&)>& fn) const {
  try {
    return map_catalogs(fn);
  } catch (const pluss::Error& e) {
    pluss::mic::rethrow_as(e, "Archive");
  }
}

Catalog Archive::squeeze() const {
  PLUSS_CHECK(depth() == 1, "Archive::squeeze requires depth == 1");
  return catalog(0);
}

Archive Archive::map(const std::function<StreamValue(const StreamValue&)>& fn) const {
  PLUSS_CHECK(static_cast<bool>(fn), "Archive::map: callback is empty");
  return delegate_([&](const Catalog& catalog) {
    return catalog.map([&](const Stream& stream) { return stream.map(fn); });
  });
}

Archive Archive::flow(const std::function<Archive(const Archive&)>& fn) const {
  PLUSS_CHECK(static_cast<bool>(fn), "Archive::flow: callback is empty");
  auto result = fn(*this);
  PLUSS_CHECK(result.defined(), "Archive::flow: callback returned an undefined Archive");
  return result;
}

Catalog Archive::aggregate_depth(const std::function<Catalog(const std::vector<Catalog>&)>& fn) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  PLUSS_CHECK(static_cast<bool>(fn), "Archive::aggregate_depth: reducer function is empty");
  return fn(impl_ref_().catalogs_);
}

namespace {
enum class ArchiveDepthOp { Sum, Mean, Min, Max, Var, Std };
Catalog reduce_archive_depth_(const Archive& archive, const ArchiveDepthReduceOptions& options,
                              ArchiveDepthOp op) {
  PLUSS_CHECK(archive.defined(), "Archive depth reduction: undefined handle");
  PLUSS_CHECK(archive.depth() > 0, "Archive depth reduction requires at least one catalog");
  PLUSS_CHECK(options.entries.axis == Axis::Key,
              "Archive depth reduction: entries.axis must be Axis::Key");
  const auto& slices = archive.catalogs();
  // Every depth reduction coordinates Catalogs, whether each slice is
  // rectangular or ragged. Atlas is an explicit choice for strict cubes.
  std::vector<std::string> keys;
  if (options.keys == Align::Right) keys = slices.back().keys();
  else keys = slices.front().keys();

  if (options.keys == Align::Outer) {
    std::unordered_set<std::string> seen(keys.begin(), keys.end());
    for (std::size_t i = 1; i < slices.size(); ++i) {
      for (const auto& key : slices[i].keys()) {
        if (seen.insert(key).second) keys.push_back(key);
      }
    }
  } else if (options.keys == Align::Inner) {
    keys.erase(std::remove_if(keys.begin(), keys.end(), [&](const std::string& key) {
      return std::any_of(slices.begin() + 1, slices.end(), [&](const Catalog& slice) {
        return !slice.contains(key);
      });
    }), keys.end());
  } else if (options.keys == Align::Strict) {
    for (std::size_t i = 1; i < slices.size(); ++i) {
      PLUSS_CHECK(slices[i].keys() == keys,
                  "Archive depth reduction: strict key alignment requires identical key names and order");
    }
  }

  std::vector<std::pair<std::string, Stream>> result;
  result.reserve(keys.size());
  for (const auto& key : keys) {
    std::vector<std::pair<std::string, Stream>> observations;
    observations.reserve(slices.size());
    std::size_t labeled = 0;
    for (std::size_t i = 0; i < slices.size(); ++i) {
      auto stream = slices[i].get(key);
      if (!stream) continue;
      if (stream->has_label()) ++labeled;
      observations.emplace_back("depth_" + std::to_string(i), std::move(*stream));
    }
    PLUSS_CHECK(!observations.empty(), "Archive depth reduction: selected key has no observations");
    auto reduce = options.entries;
    if (options.matching == ArchiveDepthMatching::Auto) {
      PLUSS_CHECK(labeled == 0 || labeled == observations.size(),
                  "Archive depth reduction: some slices label key '" + key +
                      "' and others do not; choose Position or Label explicitly");
      reduce.align_by = labeled ? AlignBy::Label : AlignBy::Pos;
    } else {
      reduce.align_by = options.matching == ArchiveDepthMatching::Label
                            ? AlignBy::Label : AlignBy::Pos;
      PLUSS_CHECK(reduce.align_by != AlignBy::Label || labeled == observations.size(),
                  "Archive depth reduction: label matching requires labels on every participating slice");
    }
    Stream reduced;
    try {
      const Catalog across_dates(std::move(observations));
      switch (op) {
        case ArchiveDepthOp::Sum: reduced = across_dates.sum(reduce); break;
        case ArchiveDepthOp::Mean: reduced = across_dates.mean(reduce); break;
        case ArchiveDepthOp::Min: reduced = across_dates.min(reduce); break;
        case ArchiveDepthOp::Max: reduced = across_dates.max(reduce); break;
        case ArchiveDepthOp::Var: reduced = across_dates.var(reduce); break;
        case ArchiveDepthOp::Std: reduced = across_dates.std(reduce); break;
      }
    } catch (const pluss::Error& e) {
      pluss::mic::rethrow_as(e, "Archive");
    }
    result.emplace_back(key, std::move(reduced));
  }
  return Catalog(std::move(result));
}
} // namespace

Catalog Archive::sum_depth(const ArchiveDepthReduceOptions& options) const {
  return reduce_archive_depth_(*this, options, ArchiveDepthOp::Sum);
}

Catalog Archive::mean_depth(const ArchiveDepthReduceOptions& options) const {
  return reduce_archive_depth_(*this, options, ArchiveDepthOp::Mean);
}

Catalog Archive::min_depth(const ArchiveDepthReduceOptions& options) const {
  return reduce_archive_depth_(*this, options, ArchiveDepthOp::Min);
}

Catalog Archive::max_depth(const ArchiveDepthReduceOptions& options) const {
  return reduce_archive_depth_(*this, options, ArchiveDepthOp::Max);
}

Catalog Archive::var_depth(const ArchiveDepthReduceOptions& options) const {
  return reduce_archive_depth_(*this, options, ArchiveDepthOp::Var);
}

Catalog Archive::std_depth(const ArchiveDepthReduceOptions& options) const {
  return reduce_archive_depth_(*this, options, ArchiveDepthOp::Std);
}

bool Archive::has(std::string_view key) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  for (const auto& catalog : impl_ref_().catalogs_) {
    if (!catalog.contains(key)) return false;
  }
  return true;
}

Archive Archive::drop(std::span<const std::string_view> keys) const {
  return delegate_([&](const Catalog& catalog) { return catalog.drop(keys); });
}

Archive Archive::drop(std::initializer_list<std::string_view> keys) const {
  return drop(std::span<const std::string_view>(keys.begin(), keys.size()));
}

Archive Archive::drop(const std::vector<std::string>& keys) const {
  return delegate_([&](const Catalog& catalog) { return catalog.drop(keys); });
}

Archive Archive::rename(std::initializer_list<std::pair<std::string_view, std::string_view>> mapping) const {
  return delegate_([&](const Catalog& catalog) { return catalog.rename(mapping); });
}

Archive Archive::rename(std::string_view from, std::string_view to) const {
  return delegate_([&](const Catalog& catalog) { return catalog.rename(from, to); });
}

Archive Archive::fillnull(double value) const {
  return delegate_([&](const Catalog& catalog) { return catalog.fillnull(value); });
}

Archive Archive::fillnull(std::string_view value) const {
  return delegate_([&](const Catalog& catalog) { return catalog.fillnull(value); });
}

Archive Archive::fillnull(const pluss::Timeline& value) const {
  return delegate_([&](const Catalog& catalog) { return catalog.fillnull(value); });
}

Archive Archive::fillnull(const pluss::Duration& value) const {
  return delegate_([&](const Catalog& catalog) { return catalog.fillnull(value); });
}

Archive Archive::dropnull(pluss::msharp::RangeView::Of<std::string_view> keys, bool all) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropnull(keys, all); });
}

Archive Archive::ffill() const {
  return delegate_([](const Catalog& catalog) { return catalog.ffill(); });
}

Archive Archive::bfill() const {
  return delegate_([](const Catalog& catalog) { return catalog.bfill(); });
}

Archive Archive::isnull() const {
  return delegate_([](const Catalog& catalog) { return catalog.isnull(); });
}

Archive Archive::dropnull(const pluss::table::DataFrame::DropOptions& options) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropnull(options); });
}

Archive Archive::isnull(const TabelizePolicy& policy) const {
  return delegate_([&](const Catalog& catalog) { return catalog.isnull(policy); });
}

Archive Archive::notnull(const TabelizePolicy& policy) const {
  return delegate_([&](const Catalog& catalog) { return catalog.notnull(policy); });
}

Archive Archive::isabsent(const TabelizePolicy& policy) const {
  return delegate_([&](const Catalog& catalog) { return catalog.isabsent(policy); });
}

Archive Archive::fillabsent(const pluss::mic::FillValue& value, const TabelizePolicy& policy) const {
  return delegate_([&](const Catalog& catalog) { return catalog.fillabsent(value, policy); });
}

Archive Archive::count_kinds() const {
  return delegate_([](const Catalog& catalog) { return catalog.count_kinds(); });
}

Archive Archive::notnull() const {
  return delegate_([](const Catalog& catalog) { return catalog.notnull(); });
}

Archive Archive::invalid() const {
  return delegate_([](const Catalog& catalog) { return catalog.invalid(); });
}

Archive Archive::isnan() const {
  return delegate_([](const Catalog& catalog) { return catalog.isnan(); });
}

Archive Archive::notnan() const {
  return delegate_([](const Catalog& catalog) { return catalog.notnan(); });
}

Archive Archive::isinf() const {
  return delegate_([](const Catalog& catalog) { return catalog.isinf(); });
}

Archive Archive::isposinf() const {
  return delegate_([](const Catalog& catalog) { return catalog.isposinf(); });
}

Archive Archive::isneginf() const {
  return delegate_([](const Catalog& catalog) { return catalog.isneginf(); });
}

Archive Archive::notinf() const {
  return delegate_([](const Catalog& catalog) { return catalog.notinf(); });
}

Archive Archive::dropnan(pluss::msharp::RangeView::Of<std::string_view> keys, bool all) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropnan(keys, all); });
}

Archive Archive::dropinvalid(pluss::msharp::RangeView::Of<std::string_view> keys, bool all) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropinvalid(keys, all); });
}

Archive Archive::dropinf(pluss::msharp::RangeView::Of<std::string_view> keys, bool all) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropinf(keys, all); });
}

Archive Archive::dropposinf(pluss::msharp::RangeView::Of<std::string_view> keys, bool all) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropposinf(keys, all); });
}

Archive Archive::dropneginf(pluss::msharp::RangeView::Of<std::string_view> keys, bool all) const {
  return delegate_([&](const Catalog& catalog) { return catalog.dropneginf(keys, all); });
}

Archive Archive::fillnan(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Archive::fillnan");
  return delegate_([&](const Catalog& catalog) { return catalog.fillnan(value); });
}

Archive Archive::fillinvalid(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Archive::fillinvalid");
  return delegate_([&](const Catalog& catalog) { return catalog.fillinvalid(value); });
}

Archive Archive::fillinf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Archive::fillinf");
  return delegate_([&](const Catalog& catalog) { return catalog.fillinf(value); });
}

Archive Archive::fillposinf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Archive::fillposinf");
  return delegate_([&](const Catalog& catalog) { return catalog.fillposinf(value); });
}

Archive Archive::fillneginf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("Archive::fillneginf");
  return delegate_([&](const Catalog& catalog) { return catalog.fillneginf(value); });
}

ArchiveCastAccessor Archive::cast() const {
  if (empty()) return ArchiveCastAccessor(*this, {}, {});
  return ArchiveCastAccessor(*this, catalog(0).keys(), {});
}

ArchiveCastAccessor Archive::cast(const pluss::table::ShelfCastOptions& options) const {
  if (empty()) return ArchiveCastAccessor(*this, {}, options);
  return ArchiveCastAccessor(*this, catalog(0).keys(), options);
}

Archive Archive::cast(pluss::table::ShelfCastTarget target,
                      const pluss::table::ShelfCastOptions& options) const {
  return delegate_([&](const Catalog& catalog) { return catalog.cast(target, options); });
}

ArchiveTimelineAccessor Archive::tl() const {
  if (empty()) return ArchiveTimelineAccessor(*this, {});
  return ArchiveTimelineAccessor(*this, catalog(0).keys());
}

ArchiveTimeSeriesAccessor Archive::ts() const {
  if (empty()) return ArchiveTimeSeriesAccessor(*this, {});
  return ArchiveTimeSeriesAccessor(*this, catalog(0).keys());
}

Archive Archive::astype(pluss::codem::ScalarType dtype) const {
  return delegate_([&](const Catalog& catalog) { return catalog.astype(dtype); });
}

Archive Archive::distinct(DistinctOptions options) const {
  return delegate_([&](const Catalog& catalog) { return catalog.distinct(options); });
}

Archive Archive::freq(FreqOptions options) const {
  return delegate_([&](const Catalog& catalog) { return catalog.freq(options); });
}

Archive Archive::ndistinct(DistinctOptions options) const {
  return delegate_([&](const Catalog& catalog) { return catalog.ndistinct(options); });
}

pluss::table::Atlas Archive::tabelize(const TabelizePolicy& policy) const {
  PLUSS_CHECK(defined(), "Archive: undefined handle");
  std::vector<pluss::table::DataFrame> frames;
  frames.reserve(impl_ref_().catalogs_.size());
  // Strict positional conversion of rectangular catalogs needs no alignment
  // planner or value gather. Stream::to_shelf shares the typed payload; Atlas
  // still validates the schema and dimensions across all frames below.
  const bool direct_rectangular = policy.align == Align::Strict &&
      policy.align_by == AlignBy::Pos && policy.fill == FillPolicy::Null &&
      !policy.fill_scalar && policy.fills.empty() && !policy.anchor &&
      !policy.include_label_feature &&
      std::all_of(impl_ref_().catalogs_.begin(), impl_ref_().catalogs_.end(),
                  [](const Catalog& catalog) {
                    if (catalog.empty() || catalog.minentries() != catalog.maxentries()) return false;
                    const auto keys = catalog.keys();
                    return std::all_of(keys.begin(), keys.end(),
                                       [&](const std::string& key) { return !catalog.keys(key).has_label(); });
                  });
  // Catalogs of different lengths: padding is opt-in. Strict refuses and says how to pad; Outer pads every catalog to the longest
  // and Inner cuts every catalog to the shortest, by giving each catalog one helper key of that length that the catalog's own
  // alignment and fill then act on, and dropping it again afterwards.
  std::optional<std::int64_t> common_rows;
  if (!direct_rectangular && !impl_ref_().catalogs_.empty()) {
    std::int64_t lo = std::numeric_limits<std::int64_t>::max(), hi = 0;
    bool differ = false;
    for (const auto& c : impl_ref_().catalogs_) {
      if (c.empty()) continue;
      lo = std::min(lo, c.minentries());
      hi = std::max(hi, c.maxentries());
    }
    for (const auto& c : impl_ref_().catalogs_)
      if (!c.empty() && (c.minentries() != lo || c.maxentries() != hi)) differ = true;
    if (differ && hi != lo) {
      if (policy.align == Align::Strict || policy.align == Align::Left || policy.align == Align::Right) {
        const bool ragged_inside = std::any_of(impl_ref_().catalogs_.begin(), impl_ref_().catalogs_.end(),
                                               [](const Catalog& c) { return !c.empty() && c.minentries() != c.maxentries(); });
        if (!ragged_inside) {
          PLUSS_FAIL("Archive::tabelize: the catalogs have different record counts (" + std::to_string(lo) + " to " + std::to_string(hi) +
                     "); padding is opt-in. Pass a TabelizePolicy with align Outer to pad every catalog to the longest (and a fill), or Inner to cut every catalog to the shortest.");
        }
      } else if (policy.align == Align::Outer) {
        common_rows = hi;
      } else if (policy.align == Align::Inner) {
        common_rows = lo;
      }
    }
  }
  constexpr const char* pad_key = "__archive_rows__";
  for (const auto& c : impl_ref_().catalogs_) {
    if (common_rows && !c.empty()) {
      try {
        auto padded = c.assign(pad_key, Stream(pluss::series::zeros({*common_rows}, pluss::codem::ScalarType::Float64),
                                            pluss::series::zeros({*common_rows}, pluss::codem::ScalarType::Bool)));
        auto frame = padded.tabelize(policy);
        frames.push_back(frame.drop(std::vector<std::string_view>{pad_key}));
      } catch (const pluss::Error& e) {
        pluss::mic::rethrow_as(e, "Archive");
      }
      continue;
    }
    if (direct_rectangular) {
      std::vector<std::pair<std::string, pluss::table::Shelf>> columns;
      columns.reserve(static_cast<std::size_t>(c.nkeys()));
      for (const auto& key : c.keys()) columns.emplace_back(key, c.keys(key).to_shelf());
      frames.emplace_back(std::move(columns));
    } else {
      try {
        frames.push_back(c.tabelize(policy));
      } catch (const pluss::Error& e) {
        pluss::mic::rethrow_as(e, "Archive");
      }
    }
  }

  std::optional<pluss::table::Shelf> labels = std::nullopt;
  if (impl_ref_().depth_labels_.has_value()) {
    labels = impl_ref_().depth_labels_->to_shelf();
  }
  try {
    return pluss::table::Atlas(std::move(frames), std::move(labels));
  } catch (const pluss::Error& e) {
    pluss::mic::rethrow_as(e, "Archive");
  }
}

pluss::scribble::Axel Archive::scribbelize() const {
  PLUSS_CHECK(defined(), "Archive::scribbelize: archive undefined");
  const auto& source = catalogs();
  std::vector<pluss::scribble::Registry> out;
  out.reserve(source.size());
  for (const auto& catalog : source) {
    try {
      out.push_back(catalog.scribbelize());
    } catch (const pluss::Error& e) {
      pluss::mic::rethrow_as(e, "Archive");
    }
  }
  std::optional<pluss::scribble::Slot> labels = std::nullopt;
  if (label().has()) {
    labels = label().values().scribbelize();
  }
  return pluss::scribble::Axel(std::move(out), std::move(labels));
}

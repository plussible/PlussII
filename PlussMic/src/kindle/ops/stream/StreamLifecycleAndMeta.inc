Stream::Stream(pluss::msharp::intrusive_ptr<detail::StreamImpl> impl) : impl_(std::move(impl)) {}

Stream::Stream() = default;

Stream::Stream(const pluss::Series& data,
               std::optional<pluss::Series> validity_mask,
               std::optional<pluss::table::Shelf> cases)
    : impl_(pluss::msharp::make_intrusive<detail::StreamImpl>(Payload{data}, std::move(validity_mask), std::move(cases))) {}

Stream::Stream(const pluss::Note& data,
               std::optional<pluss::Series> validity_mask,
               std::optional<pluss::table::Shelf> cases)
    : impl_(pluss::msharp::make_intrusive<detail::StreamImpl>(Payload{data}, std::move(validity_mask), std::move(cases))) {}

Stream::Stream(const pluss::Timeline& data,
               std::optional<pluss::Series> validity_mask,
               std::optional<pluss::table::Shelf> cases)
    : impl_(pluss::msharp::make_intrusive<detail::StreamImpl>(Payload{data}, std::move(validity_mask), std::move(cases))) {}

Stream::Stream(const pluss::Duration& data,
               std::optional<pluss::Series> validity_mask,
               std::optional<pluss::table::Shelf> cases)
    : impl_(pluss::msharp::make_intrusive<detail::StreamImpl>(Payload{data}, std::move(validity_mask), std::move(cases))) {}

Stream::Stream(const Stream& other) = default;
Stream::Stream(Stream&& other) noexcept = default;
Stream& Stream::operator=(const Stream& other) = default;
Stream& Stream::operator=(Stream&& other) noexcept = default;
Stream::~Stream() = default;

Stream Stream::from_shelf(const pluss::table::Shelf& shelf, std::optional<pluss::table::Shelf> cases) try {
  PLUSS_CHECK(shelf.defined(), "Stream::from_shelf requires a defined shelf");
  auto with_name = [&](Stream out) {
    return shelf.named() ? out.name(shelf.name()) : out;
  };
  switch (shelf.kind()) {
    case pluss::table::ShelfKind::Series:
      return with_name(Stream(shelf.as_series(), pluss::table::detail::validity_mask(shelf), std::move(cases)));
    case pluss::table::ShelfKind::Note:
      return with_name(Stream(shelf.as_note(), pluss::table::detail::validity_mask(shelf), std::move(cases)));
    case pluss::table::ShelfKind::Timeline:
      return with_name(Stream(shelf.as_timeline(), pluss::table::detail::validity_mask(shelf), std::move(cases)));
    case pluss::table::ShelfKind::Duration:
      return with_name(Stream(shelf.as_duration(), pluss::table::detail::validity_mask(shelf), std::move(cases)));
  }
  pluss::codem::throw_error("Stream::from_shelf: unsupported shelf kind");
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

bool Stream::defined() const noexcept try { return static_cast<bool>(impl_); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
bool Stream::unique() const noexcept try { return defined() && impl_.use_count() == 1; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

std::int64_t Stream::size() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().size_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

std::int64_t Stream::ncases() const try { return size(); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

std::int64_t Stream::nrecords() const try {
  return size();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

bool Stream::empty() const try {
  return size() == 0;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

std::pair<std::int64_t, std::int64_t> Stream::shape() const try {
  return {size(), 1};
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamKind Stream::kind() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().kind_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

std::string Stream::ptype() const try {
  switch (kind()) {
    case StreamKind::Series:
      return "Series";
    case StreamKind::Note:
      return "Note";
    case StreamKind::Timeline:
      return "Timeline";
    case StreamKind::Duration:
      return "Duration";
  }
  PLUSS_FAIL("Stream::ptype: unknown StreamKind");
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

std::string Stream::dtype() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().dtype_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

bool Stream::named() const try { return has_meta("name"); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

std::string Stream::name() const try {
  PLUSS_CHECK(named(), "Stream::name: name is not set");
  return *meta("name");
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::name(std::string value) const try {
  PLUSS_CHECK(!value.empty(), "Stream::name: name must not be empty");
  return with_meta("name", std::move(value));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::unname() const try { return drop_meta("name"); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

Stream Stream::isnull() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().isnull(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::notnull() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().notnull(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::invalid() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().invalid(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::isnan() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().isnan(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::notnan() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().notnan(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::isinf() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().isinf(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::isposinf() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().isposinf(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::isneginf() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().isneginf(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::notinf() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().notinf(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::isfinite() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return Stream::from_shelf(to_shelf().isfinite(), copy_label(*this));
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

std::int64_t Stream::nnull() const try { return to_shelf().nnull(); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
std::int64_t Stream::nnan() const try { return to_shelf().nnan(); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
std::int64_t Stream::nposinf() const try { return to_shelf().nposinf(); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
std::int64_t Stream::nneginf() const try { return to_shelf().nneginf(); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

Stream Stream::fillnan(const pluss::mic::FillValue& fill_value) const try {
  const double value = fill_value.number("Stream::fillnan");
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillnan(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillinvalid(const pluss::mic::FillValue& fill_value) const try {
  const double value = fill_value.number("Stream::fillinvalid");
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillinvalid(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillinf(const pluss::mic::FillValue& fill_value) const try {
  const double value = fill_value.number("Stream::fillinf");
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillinf(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillposinf(const pluss::mic::FillValue& fill_value) const try {
  const double value = fill_value.number("Stream::fillposinf");
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillposinf(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillneginf(const pluss::mic::FillValue& fill_value) const try {
  const double value = fill_value.number("Stream::fillneginf");
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillneginf(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillnull(double value) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillnull(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillnull(std::string_view value) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillnull(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillnull(const pluss::Timeline& value) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.fillnull(value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::fillnull(const pluss::Duration& value) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) {
    return t.fillnull(value);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::fillnull_(double value) try { return *this = fillnull(value); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream& Stream::fillnull_(std::string_view value) try { return *this = fillnull(value); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream& Stream::fillnull_(const pluss::Timeline& value) try { return *this = fillnull(value); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream& Stream::fillnull_(const pluss::Duration& value) try { return *this = fillnull(value); } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

Stream Stream::abs() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [](const pluss::table::Shelf& t) { return t.abs(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::clip(double min_value, double max_value) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  PLUSS_CHECK(min_value <= max_value, "Stream::clip: min_value must not be above max_value");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.clip(min_value, max_value); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::log() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [](const pluss::table::Shelf& t) { return t.log(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::exp() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [](const pluss::table::Shelf& t) { return t.exp(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

// The element-wise maths of a Shelf, one method each: the result has the length and the label of the stream, a null stays null, and a
// whole-number stream is read as Float64.
#define PLUSS_STREAM_MATH(method)                                                                                  \
  Stream Stream::method() const try {                                                                              \
    PLUSS_CHECK(defined(), "Stream: undefined handle");                                                           \
    return unary_stream_same_label(*this, [](const pluss::table::Shelf& t) { return t.method(); });               \
  } catch (const pluss::Error& e) {                                                                                \
    pluss::mic::rethrow_as(e, "Stream");                                                                           \
  }
PLUSS_STREAM_MATH(sqrt)
PLUSS_STREAM_MATH(sin)
PLUSS_STREAM_MATH(cos)
PLUSS_STREAM_MATH(tan)
PLUSS_STREAM_MATH(asin)
PLUSS_STREAM_MATH(acos)
PLUSS_STREAM_MATH(atan)
PLUSS_STREAM_MATH(sinh)
PLUSS_STREAM_MATH(cosh)
PLUSS_STREAM_MATH(tanh)
PLUSS_STREAM_MATH(floor)
PLUSS_STREAM_MATH(ceil)
PLUSS_STREAM_MATH(trunc)
PLUSS_STREAM_MATH(sign)
PLUSS_STREAM_MATH(log10)
PLUSS_STREAM_MATH(log2)
PLUSS_STREAM_MATH(log1p)
PLUSS_STREAM_MATH(expm1)
PLUSS_STREAM_MATH(asinh)
PLUSS_STREAM_MATH(acosh)
PLUSS_STREAM_MATH(atanh)
PLUSS_STREAM_MATH(reciprocal)
PLUSS_STREAM_MATH(erf)
PLUSS_STREAM_MATH(erfc)
PLUSS_STREAM_MATH(lgamma)
PLUSS_STREAM_MATH(sigmoid)
PLUSS_STREAM_MATH(cbrt)
PLUSS_STREAM_MATH(exp2)
PLUSS_STREAM_MATH(logit)
PLUSS_STREAM_MATH(frac)
#undef PLUSS_STREAM_MATH

Stream Stream::add(double other) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.add(other); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::add(const Stream& other) const try {
  PLUSS_CHECK(defined() && other.defined(), "Stream::add: undefined operand");
  return *this + other;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::sub(double other) const try { return *this - other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::sub(const Stream& other) const try { return *this - other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::mul(double other) const try { return *this * other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::mul(const Stream& other) const try { return *this * other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::div(double other) const try { return *this / other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::div(const Stream& other) const try { return *this / other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::mod(double other) const try { return *this % other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }
Stream Stream::mod(const Stream& other) const try { return *this % other; } catch (const pluss::Error& e) { pluss::mic::rethrow_as(e, "Stream"); }

Stream Stream::pow(double other) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.pow(other); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::pow(const Stream& other) const try {
  PLUSS_CHECK(defined() && other.defined(), "Stream::pow: undefined operand");
  return carry_meta(Stream::from_shelf(to_shelf().pow(other.to_shelf()), copy_label(*this)), *this);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::round(std::int64_t decimals) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.round(decimals); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::bucketize(pluss::msharp::RangeView::Double bins,
                         pluss::msharp::RangeView::Int labels,
                         bool right,
                         bool include_lowest) const try {
  PLUSS_CHECK(defined(), "Stream::bucketize: undefined operand");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& shelf) {
    return shelf.bucketize(bins, labels, right, include_lowest);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::window(std::int64_t width, pluss::table::ShelfWindowOp op,
                      std::int64_t min_periods) const try {
  PLUSS_CHECK(defined(), "Stream::window: undefined operand");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& shelf) {
    return shelf.window(width, op, min_periods);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::weigh(pluss::msharp::RangeView::Double weights,
                     pluss::table::WindowStatistic statistic,
                     std::int64_t min_count) const try {
  PLUSS_CHECK(defined(), "Stream::weigh: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& shelf) {
    return shelf.weigh(weights, statistic, min_count);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::bounded(const pluss::table::WindowBoundsFn& bounds,
                       pluss::table::WindowStatistic statistic,
                       const pluss::table::WindowOptions& options) const try {
  PLUSS_CHECK(defined(), "Stream::bounded: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& shelf) {
    return shelf.bounded(bounds, statistic, options);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::cumsum(bool skip_nulls) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.cumsum(skip_nulls); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::cumprod(bool skip_nulls) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.cumprod(skip_nulls); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::cummin(bool skip_nulls) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.cummin(skip_nulls); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::cummax(bool skip_nulls) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) { return t.cummax(skip_nulls); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::scan(pluss::table::ScanStatistic statistic, bool skip_nulls) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return unary_stream_same_label(*this, [&](const pluss::table::Shelf& t) {
    return t.scan(statistic, skip_nulls);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

bool Stream::has_mask() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().validity_mask_.has_value();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

const std::optional<pluss::Series>& Stream::validity_mask() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().validity_mask_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::with_mask(const pluss::Series& mask) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.with_mask_(mask);
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::with_mask_(const pluss::Series& mask) try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto& w = mut_impl_();
  validate_mask_size(mask, w.size_);
  w.validity_mask_ = mask;
  w.sync_fields();
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::clear_mask() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.clear_mask_();
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::clear_mask_() try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto& w = mut_impl_();
  w.validity_mask_.reset();
  w.sync_fields();
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

bool Stream::has_label() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().cases_.has_value();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

const std::optional<pluss::table::Shelf>& Stream::label() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().cases_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::with_label(const pluss::table::Shelf& label) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.with_label_(label);
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::with_label_(const pluss::table::Shelf& label) try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto& w = mut_impl_();
  validate_label_size(label, w.size_);
  w.cases_ = label;
  w.sync_fields();
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::clear_label() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.clear_label_();
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::clear_label_() try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto& w = mut_impl_();
  w.cases_.reset();
  w.sync_fields();
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

bool Stream::has_meta(std::string_view key) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().meta_.find(std::string(key)) != impl_ref_().meta_.end();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

std::optional<std::string> Stream::meta(std::string_view key) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto it = impl_ref_().meta_.find(std::string(key));
  if (it == impl_ref_().meta_.end()) return std::nullopt;
  return it->second;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

const std::unordered_map<std::string, std::string>& Stream::meta() const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return impl_ref_().meta_;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::with_meta(std::string key, std::string value) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.with_meta_(std::move(key), std::move(value));
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::with_meta_(std::string key, std::string value) try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  PLUSS_CHECK(!key.empty(), "Stream::with_meta_: key cannot be empty");
  mut_impl_().meta_[std::move(key)] = std::move(value);
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::with_meta(std::initializer_list<std::pair<std::string_view, std::string_view>> items) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.with_meta_(items);
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::with_meta_(std::initializer_list<std::pair<std::string_view, std::string_view>> items) try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  for (const auto& [k, v] : items) {
    with_meta_(std::string(k), std::string(v));
  }
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::drop_meta(std::string_view key) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  auto out = *this;
  out.drop_meta_(key);
  return out;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream& Stream::drop_meta_(std::string_view key) try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  mut_impl_().meta_.erase(std::string(key));
  return *this;
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

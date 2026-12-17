StreamCastAccessor Stream::cast() const try {
  return StreamCastAccessor(*this, {});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamCastAccessor Stream::cast(const pluss::table::ShelfCastOptions& options) const try {
  return StreamCastAccessor(*this, options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::cast(pluss::table::ShelfCastTarget target,
                    const pluss::table::ShelfCastOptions& options) const try {
  PLUSS_CHECK(defined(), "Stream: undefined handle");
  return carry_meta(shelf_accessor_stream_result(*this, [&](const pluss::table::Shelf& t) {
    switch (target) {
      case pluss::table::ShelfCastTarget::Series:
        return t.cast(options).series();
      case pluss::table::ShelfCastTarget::Note:
        return t.cast(options).note();
      case pluss::table::ShelfCastTarget::Timeline:
        return t.cast(options).timeline();
      case pluss::table::ShelfCastTarget::Duration:
        return t.cast(options).duration();
    }
    return t;
  }), *this);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream Stream::cast(pluss::table::ShelfCastTarget target,
                    std::optional<pluss::codem::ScalarType> series_dtype) const try {
  return cast(target, pluss::table::ShelfCastOptions{.series_dtype = series_dtype});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamNoteAccessor Stream::nt() const try {
  return StreamNoteAccessor(*this);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamTimelineAccessor Stream::tl() const try {
  return StreamTimelineAccessor(*this);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamTimeSeriesAccessor Stream::ts() const try {
  return StreamTimeSeriesAccessor(*this);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamLabelAccessor Stream::lbl() const try {
  return StreamLabelAccessor(*this);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamPlotAccessor Stream::plot() const try {
  return StreamPlotAccessor(*this, {});
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamPlotAccessor Stream::plot(const pluss::table::DataFramePlotOptions& options) const try {
  return StreamPlotAccessor(*this, options);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamCastAccessor::StreamCastAccessor(Stream base, pluss::table::ShelfCastOptions options)
    : base_(std::move(base)), options_(std::move(options)) {}

Stream StreamCastAccessor::series() const try {
  return base_.cast(pluss::table::ShelfCastTarget::Series, options_);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamCastAccessor::note() const try {
  return base_.cast(pluss::table::ShelfCastTarget::Note, options_);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamCastAccessor::timeline() const try {
  return base_.cast(pluss::table::ShelfCastTarget::Timeline, options_);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamCastAccessor::duration() const try {
  return base_.cast(pluss::table::ShelfCastTarget::Duration, options_);
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamNoteAccessor::StreamNoteAccessor(Stream base) : base_(std::move(base)) {}

Stream StreamNoteAccessor::strip() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().strip(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::strip(std::string_view chars) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().strip(chars); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::lstrip() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().lstrip(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::lstrip(std::string_view chars) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().lstrip(chars); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::rstrip() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().rstrip(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::rstrip(std::string_view chars) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().rstrip(chars); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::lower() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().lower(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::upper() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().upper(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::casefold() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().casefold(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::titlecase() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().titlecase(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::length() const try {
  return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.nt().length(); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::starts(std::string_view prefix) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().starts(prefix); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::ends(std::string_view suffix) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().ends(suffix); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::has(std::string_view needle,
                               const pluss::table::TextOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().has(needle, options); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::count(std::string_view pattern) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().count(pattern); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::count(std::string_view pattern,
                                 const pluss::table::TextOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.nt().count(pattern, options);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::matches(std::string_view pattern, bool full) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.nt().matches(pattern, full);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::fullmatch(std::string_view pattern) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().fullmatch(pattern); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamNoteAccessor::findall(std::string_view pattern) const try {
  return base_.to_shelf().nt().findall(pattern).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamNoteAccessor::findall(std::string_view pattern,
                                                    const pluss::table::TextOptions& options) const try {
  return base_.to_shelf().nt().findall(pattern, options).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamNoteAccessor::split(std::string_view delimiter,
                                                  std::int64_t limit,
                                                  std::string prefix) const try {
  return base_.to_shelf().nt().split(delimiter, limit, std::move(prefix)).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamNoteAccessor::split(std::string_view pattern,
                                                  const pluss::table::TextOptions& options) const try {
  return base_.to_shelf().nt().split(pattern, options).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamNoteAccessor::partition(std::string_view separator,
                                                      std::string prefix) const try {
  return base_.to_shelf().nt().partition(separator, std::move(prefix)).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::pad(std::int64_t width,
                               pluss::table::TextAlign align,
                               char fill) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().pad(width, align, fill); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::chars(std::int64_t start,
                                 std::optional<std::int64_t> stop,
                                 std::int64_t step) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().chars(start, stop, step); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::normalize(pluss::table::UnicodeForm form) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().normalize(form); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::encode(std::string_view encoding) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().encode(encoding); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamNoteAccessor::indicate(std::string_view delimiter,
                                                     std::string prefix) const try {
  return base_.to_shelf().nt().indicate(delimiter, std::move(prefix)).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::replace(std::string_view from, std::string_view to) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.nt().replace(from, to); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamNoteAccessor::replace(std::string_view from,
                                   std::string_view to,
                                   const pluss::table::TextOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.nt().replace(from, to, options);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamTimelineAccessor::StreamTimelineAccessor(Stream base) : base_(std::move(base)) {}

#define PLUSS_STREAM_TL_UNARY(method) \
  Stream StreamTimelineAccessor::method() const try { \
    return shelf_accessor_stream_result(base_, [](const pluss::table::Shelf& t) { return t.tl().method(); }); \
  } catch (const pluss::Error& e) { \
    pluss::mic::rethrow_as(e, "Stream"); \
  }

PLUSS_STREAM_TL_UNARY(isnat)
PLUSS_STREAM_TL_UNARY(valid)
PLUSS_STREAM_TL_UNARY(year)
PLUSS_STREAM_TL_UNARY(month)
PLUSS_STREAM_TL_UNARY(day)
PLUSS_STREAM_TL_UNARY(hour)
PLUSS_STREAM_TL_UNARY(minute)
PLUSS_STREAM_TL_UNARY(second)
PLUSS_STREAM_TL_UNARY(weekday)
PLUSS_STREAM_TL_UNARY(yearday)
PLUSS_STREAM_TL_UNARY(quarter)
PLUSS_STREAM_TL_UNARY(week)
PLUSS_STREAM_TL_UNARY(weekend)
PLUSS_STREAM_TL_UNARY(month_start)
PLUSS_STREAM_TL_UNARY(month_end)
PLUSS_STREAM_TL_UNARY(leap)
PLUSS_STREAM_TL_UNARY(weekday_name)
PLUSS_STREAM_TL_UNARY(month_name)
PLUSS_STREAM_TL_UNARY(iso)
PLUSS_STREAM_TL_UNARY(date)
PLUSS_STREAM_TL_UNARY(time)
PLUSS_STREAM_TL_UNARY(utc)

#undef PLUSS_STREAM_TL_UNARY

Stream StreamTimelineAccessor::fmt(std::string_view pattern) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().fmt(pattern); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::epoch(pluss::table::TimeUnit unit) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().epoch(unit); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::floor(std::string_view unit) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().floor(unit); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::ceil(std::string_view unit) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().ceil(unit); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::round(std::string_view unit) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().round(unit); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::shift(std::int64_t periods, std::string_view freq) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().shift(periods, freq); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::period(std::string_view freq) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().period(freq); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::tz(std::string_view name) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().tz(name); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimelineAccessor::localize(const pluss::table::TimelineLocalizeOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.tl().localize(options); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamTimeSeriesAccessor::StreamTimeSeriesAccessor(Stream base) : base_(std::move(base)) {}

Stream StreamTimeSeriesAccessor::returns(std::int64_t periods) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.ts().returns(periods); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::log_returns(std::int64_t periods) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.ts().log_returns(periods); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::diff(std::int64_t periods) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.ts().diff(periods); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::lag(std::int64_t periods) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.ts().lag(periods); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::lead(std::int64_t periods) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) { return t.ts().lead(periods); });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::rolling(std::int64_t window,
                                         pluss::table::WindowStatistic statistic,
                                         const pluss::table::WindowOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().rolling(window, statistic, options);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::rolling(const Stream& axis,
                                         std::string_view duration,
                                         pluss::table::WindowStatistic statistic,
                                         const pluss::table::StatisticOptions& options,
                                         pluss::table::WindowClosure closure) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().rolling(axis.to_shelf(), duration, statistic, options, closure);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::rolling(const Stream& axis,
                                         const Stream& groups,
                                         std::string_view duration,
                                         pluss::table::WindowStatistic statistic,
                                         const pluss::table::StatisticOptions& options,
                                         pluss::table::WindowClosure closure) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().rolling(axis.to_shelf(), groups.to_shelf(), duration, statistic, options, closure);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::timed(const Stream& axis,
                                       std::int64_t duration_nanos,
                                       pluss::table::TimeWindowStatistic statistic,
                                       const pluss::table::StatisticOptions& options,
                                       pluss::table::WindowClosure closure) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().timed(axis.to_shelf(), duration_nanos, statistic, options, closure);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::grouped(const Stream& groups,
                                         std::int64_t window,
                                         pluss::table::WindowStatistic statistic,
                                         const pluss::table::WindowOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().grouped(groups.to_shelf(), window, statistic, options);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::expanding(pluss::table::WindowStatistic statistic,
                                           const pluss::table::StatisticOptions& options) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().expanding(statistic, options);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::ewm(double alpha,
                                     pluss::table::WindowStatistic statistic,
                                     bool adjusted,
                                     bool bias_corrected,
                                     std::int64_t min_count,
                                     bool ignore_nulls) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().ewm(alpha, statistic, adjusted, bias_corrected, min_count, ignore_nulls);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::zscore_rolling(std::int64_t window,
                                                std::int64_t min_periods,
                                                double epsilon) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().zscore_rolling(window, min_periods, epsilon);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::fill_gaps(pluss::subsp::stats::ts::GapFillMode mode,
                                           std::optional<double> constant) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().fill_gaps(mode, constant);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::align_to(const Stream& source_axis,
                                          const Stream& target_axis,
                                          pluss::table::TsAlignMode mode) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().align_to(source_axis.to_shelf(), target_axis.to_shelf(), mode);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::align_to(const Stream& source_axis,
                                          const Stream& target_axis,
                                          pluss::table::TsAlignMode mode,
                                          pluss::subsp::stats::ts::GapFillMode fill_mode,
                                          std::optional<double> constant) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().align_to(source_axis.to_shelf(), target_axis.to_shelf(), mode, fill_mode, constant);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamTimeSeriesAccessor::lag_block(pluss::msharp::RangeView::Int lags) const try {
  return base_.to_shelf().ts().lag_block(lags).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamTimeSeriesAccessor::rolling_block(
    pluss::msharp::RangeView::Int windows,
    const pluss::table::TsRollingBlockOptions& options) const try {
  return base_.to_shelf().ts().rolling_block(windows, options).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Catalog StreamTimeSeriesAccessor::calendar(const Stream& axis) const try {
  return base_.to_shelf().ts().calendar(axis.to_shelf()).kindelize();
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

Stream StreamTimeSeriesAccessor::sort(const Stream& axis,
                                      bool ascending,
                                      bool nulls_last) const try {
  return shelf_accessor_stream_result(base_, [&](const pluss::table::Shelf& t) {
    return t.ts().sort(axis.to_shelf(), ascending, nulls_last);
  });
} catch (const pluss::Error& e) {
  pluss::mic::rethrow_as(e, "Stream");
}

StreamLabelAccessor::StreamLabelAccessor(Stream base) : base_(std::move(base)) {}

Stream StreamLabelAccessor::values() const {
  const auto out = base_.to_shelf().label().values();
  return Stream::from_shelf(out, shelf_output_labels(out));
}

bool StreamLabelAccessor::has() const {
  return base_.has_label();
}

Stream StreamLabelAccessor::set(const Stream& labels) const {
  return set(labels.to_shelf());
}

Stream StreamLabelAccessor::set(const pluss::table::Shelf& labels) const {
  const auto out = base_.to_shelf().label().set(labels);
  return Stream::from_shelf(out, shelf_output_labels(out));
}

Stream StreamLabelAccessor::range() const {
  const auto out = base_.to_shelf().label().range();
  return Stream::from_shelf(out, shelf_output_labels(out));
}

Stream StreamLabelAccessor::reset() const {
  const auto out = base_.to_shelf().label().reset();
  return Stream::from_shelf(out, shelf_output_labels(out));
}

Stream StreamLabelAccessor::align(const Stream& target_labels,
                                  const pluss::table::AlignOptions& options) const {
  return align(target_labels.to_shelf(), options);
}

Stream StreamLabelAccessor::align(const pluss::table::Shelf& target_labels,
                                  const pluss::table::AlignOptions& options) const {
  const auto out = base_.to_shelf().label().align(target_labels, options);
  return Stream::from_shelf(out, shelf_output_labels(out));
}

StreamPlotAccessor::StreamPlotAccessor(Stream base, pluss::table::DataFramePlotOptions options)
    : base_(std::move(base)), options_(std::move(options)) {}

// The charts are built from a one-column table, so an error from that layer names it; the caller used the stream.
[[noreturn]] void rethrow_plot_error_(const pluss::Error& error) {
  const std::string message = error.message();
  const auto renamed = pluss::mic::replace_word(message, "DataFrame", "Stream");
  if (renamed != message) PLUSS_FAIL(renamed);
  pluss::mic::rethrow_as(error, "Stream");
}

pluss::pl::Studio StreamPlotAccessor::line() const try {
  return base_.to_shelf().plot(options_).line();
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::line(const Stream& x) const try {
  return base_.to_shelf().plot(options_).line(x.to_shelf());
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::line(const pluss::table::LinePlotOptions& options) const try {
  return base_.to_shelf().plot(options_).line(options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::line(const Stream& x,
                                           const pluss::table::LinePlotOptions& options) const try {
  return base_.to_shelf().plot(options_).line(x.to_shelf(), options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

// The rest of Shelf's plots, each straight through Shelf's accessor (a Stream is a Shelf with labels).
#define PLUSS_STREAM_PLOT(method, params, args)                                  \
  pluss::pl::Studio StreamPlotAccessor::method params const try {                    \
    return base_.to_shelf().plot(options_).method args;                          \
  } catch (const pluss::Error& e) { \
    rethrow_plot_error_(e); \
  }
PLUSS_STREAM_PLOT(step, (), ())
PLUSS_STREAM_PLOT(step, (const Stream& x), (x.to_shelf()))
PLUSS_STREAM_PLOT(step, (const pluss::table::StepPlotOptions& o), (o))
PLUSS_STREAM_PLOT(step, (const Stream& x, const pluss::table::StepPlotOptions& o), (x.to_shelf(), o))
PLUSS_STREAM_PLOT(area, (), ())
PLUSS_STREAM_PLOT(area, (const Stream& x), (x.to_shelf()))
PLUSS_STREAM_PLOT(area, (const pluss::table::AreaPlotOptions& o), (o))
PLUSS_STREAM_PLOT(area, (const Stream& x, const pluss::table::AreaPlotOptions& o), (x.to_shelf(), o))
PLUSS_STREAM_PLOT(box, (const pluss::table::BoxPlotOptions& o), (o))
PLUSS_STREAM_PLOT(violin, (const pluss::table::ViolinPlotOptions& o), (o))
PLUSS_STREAM_PLOT(violin, (const Stream& group), (group.to_shelf()))
PLUSS_STREAM_PLOT(violin, (const Stream& group, const pluss::table::ViolinPlotOptions& o), (group.to_shelf(), o))
PLUSS_STREAM_PLOT(pie, (), ())
PLUSS_STREAM_PLOT(pie, (const pluss::table::PiePlotOptions& o), (o))
PLUSS_STREAM_PLOT(pie, (const Stream& labels), (labels.to_shelf()))
PLUSS_STREAM_PLOT(pie, (const Stream& labels, const pluss::table::PiePlotOptions& o), (labels.to_shelf(), o))
PLUSS_STREAM_PLOT(lag, (const pluss::table::LagPlotOptions& o), (o))
PLUSS_STREAM_PLOT(act, (const pluss::table::ActPlotOptions& o), (o))
PLUSS_STREAM_PLOT(bootstrap, (const pluss::table::BootstrapPlotOptions& o), (o))
PLUSS_STREAM_PLOT(brief, (const pluss::table::BriefPlotOptions& o), (o))
#undef PLUSS_STREAM_PLOT

pluss::pl::Studio StreamPlotAccessor::hist(std::int64_t bins) const try {
  return base_.to_shelf().plot(options_).hist(bins);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::hist(const pluss::table::HistPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).hist(options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::bar() const try {
  return base_.to_shelf().plot(options_).bar();
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::bar(const Stream& x) const try {
  return base_.to_shelf().plot(options_).bar(x.to_shelf());
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::bar(const pluss::table::BarPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).bar(options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::bar(const Stream& x,
                                          const pluss::table::BarPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).bar(x.to_shelf(), options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::scatter(const Stream& x) const try {
  return base_.to_shelf().plot(options_).scatter(x.to_shelf());
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::scatter(const Stream& x,
                                              const pluss::table::ScatterPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).scatter(x.to_shelf(), options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::scatter(const Stream& x, const Stream& hue) const try {
  return base_.to_shelf().plot(options_).scatter(x.to_shelf(), hue.to_shelf());
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::scatter(const Stream& x,
                                              const Stream& hue,
                                              const pluss::table::ScatterPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).scatter(x.to_shelf(), hue.to_shelf(), options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::density(std::int64_t points) const try {
  return base_.to_shelf().plot(options_).density(points);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::density(const pluss::table::DensityPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).density(options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::auto_plot() const try {
  return base_.to_shelf().plot(options_).auto_plot();
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

pluss::pl::Studio StreamPlotAccessor::auto_plot(const pluss::table::AutoPlotOptions& options) const try {
  return base_.to_shelf().plot(options_).auto_plot(options);
} catch (const pluss::Error& e) {
  rethrow_plot_error_(e);
}

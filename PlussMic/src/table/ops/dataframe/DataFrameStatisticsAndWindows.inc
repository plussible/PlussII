namespace {

pluss::codem::ScalarType statistics_compute_type_(const pluss::Series& values) {
  return values.platform() == pluss::codem::Platform::CPU
             ? pluss::codem::ScalarType::Float64
             : pluss::codem::ScalarType::Float32;
}

pluss::Series column_from_matrix_(const pluss::Series& matrix, std::int64_t column) {
  auto index = pluss::series::arange(
      column,
      column + 1,
      1,
      pluss::codem::ScalarType::Int64,
      matrix.platform());
  return matrix.index_select(1, index).reshape({matrix.sizes()[0]});
}

DataFrame frame_from_matrix_(const pluss::Series& matrix,
                             const pluss::Series& valid,
                             const std::vector<std::string>& names,
                             const Shelf& cases) {
  PLUSS_CHECK(matrix.dim() == 2, "frame_from_matrix: expected a two-dimensional value matrix");
  PLUSS_CHECK(matrix.sizes()[1] == static_cast<std::int64_t>(names.size()),
              "frame_from_matrix: feature count mismatch");
  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(names.size());
  for (std::size_t i = 0; i < names.size(); ++i) {
    const auto value_column = column_from_matrix_(matrix, static_cast<std::int64_t>(i));
    const auto valid_column =
        valid.dim() == 1 ? valid : column_from_matrix_(valid, static_cast<std::int64_t>(i));
    columns.emplace_back(names[i], Shelf(value_column, valid_column));
  }
  return DataFrame(std::move(columns), cases);
}

pluss::Series statistic_validity_(const ReduceMatrix_& matrix,
                                  std::int64_t axis,
                                  std::int64_t min_count) {
  PLUSS_CHECK(min_count >= 0, "statistics: min_count must be >= 0");
  return matrix.valid.to(pluss::codem::ScalarType::Int64).sum(axis).ge(
      static_cast<double>(min_count));
}

Shelf labelled_statistic_(pluss::Series values,
                           pluss::Series valid,
                           const detail::DataFrameImpl& src,
                           const ReduceMatrix_& matrix,
                           std::int64_t axis) {
  return with_reduce_labels_(
      Shelf(std::move(values), std::move(valid)), src, matrix.names, axis);
}

template <class Operation>
DataFrame delegate_numeric_shelves_(const detail::DataFrameImpl& src,
                                    Operation&& operation) {
  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(src.names_.size());
  for (std::size_t i = 0; i < src.names_.size(); ++i) {
    const auto& source = src.columns_[i];
    columns.emplace_back(
        src.names_[i],
        source.kind() == ShelfKind::Series &&
                is_numeric_series_type(source.as_series())
            ? operation(source)
            : source);
  }
  return DataFrame(std::move(columns), src.cases_);
}

template <class Operation>
Shelf reduce_numeric_shelves_(const detail::DataFrameImpl& src,
                               Operation&& operation,
                               std::string_view where) {
  std::vector<std::string> names;
  std::vector<pluss::Series> values;
  std::vector<pluss::Series> validity;
  for (std::size_t i = 0; i < src.names_.size(); ++i) {
    const auto& source = src.columns_[i];
    if (source.kind() != ShelfKind::Series ||
        !is_numeric_series_type(source.as_series())) {
      continue;
    }
    auto reduced = operation(source).shelf();
    PLUSS_CHECK(reduced.kind() == ShelfKind::Series && reduced.size() == 1,
                std::string(where) +
                    ": Shelf reduction must return one numeric value");
    names.push_back(src.names_[i]);
    values.push_back(reduced.as_series());
    validity.push_back(reduced.notnull().as_series());
  }
  PLUSS_CHECK(!values.empty(), std::string(where) + ": no numeric features");
  return Shelf(
             pluss::series::pile(values, 0).reshape(
                 {static_cast<std::int64_t>(values.size())}),
             pluss::series::pile(validity, 0).reshape(
                 {static_cast<std::int64_t>(validity.size())}))
      .label().set(make_note_shelf(names));
}

Shelf pad_modes_(const Shelf& source, std::int64_t size) {
  PLUSS_CHECK(source.size() <= size, "pad_modes: invalid output size");
  if (source.size() == size) {
    return source;
  }
  const auto padding = size - source.size();
  auto valid_padding = pluss::series::zeros(
      {padding}, pluss::codem::ScalarType::Bool);
  if (source.kind() == ShelfKind::Series) {
    const auto platform = source.as_series().platform();
    auto values = pluss::series::zeros(
        {padding}, source.as_series().scalar_type(), platform);
    if (platform != pluss::codem::Platform::CPU) {
      valid_padding = valid_padding.to(platform);
    }
    return Shelf(
        source.as_series().unite({values}, 0, true),
        source.notnull().as_series().unite({valid_padding}, 0, true));
  }
  if (source.kind() == ShelfKind::Timeline || source.kind() == ShelfKind::Duration) {
    std::vector<std::int64_t> indices;
    indices.reserve(static_cast<std::size_t>(size));
    for (std::int64_t i = 0; i < source.size(); ++i) {
      indices.push_back(i);
    }
    indices.resize(static_cast<std::size_t>(size), 0);
    auto output = source.take(indices);
    auto output_valid =
        source.notnull().as_series().unite(
            {valid_padding}, 0, true);
    const auto platform = output.kind() == ShelfKind::Timeline
                              ? output.as_timeline().epoch_nanos().platform()
                              : pluss::codem::Platform::CPU;
    if (output_valid.platform() != platform) {
      output_valid = output_valid.to(platform);
    }
    return detail::with_mask(output, output_valid);
  }
  std::vector<std::string> padded;
  padded.reserve(static_cast<std::size_t>(size));
  for (const auto value : source.as_note().vector()) {
    padded.emplace_back(value);
  }
  padded.resize(static_cast<std::size_t>(size));
  return Shelf(
      pluss::make_note(padded),
      source.notnull().as_series().unite({valid_padding}, 0, true));
}

enum class RunningOp_ : std::uint8_t { Sum, Product, Minimum, Maximum };

DataFrame running_statistic_(const detail::DataFrameImpl& src,
                             RunningOp_ op,
                             bool skip_nulls,
                             std::string_view where) {
  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(src.names_.size());
  for (std::size_t i = 0; i < src.names_.size(); ++i) {
    const auto& source = src.columns_[i];
    if (source.kind() != ShelfKind::Series ||
        !is_numeric_series_type(source.as_series())) {
      columns.emplace_back(src.names_[i], source);
      continue;
    }
    auto values = source.as_series().to(statistics_compute_type_(source.as_series()));
    auto valid = source.notnull().as_series().to(values.platform());
    const auto invalid = valid.logical_not();
    pluss::Series result = pluss::series::undefined();
    switch (op) {
      case RunningOp_::Sum:
        result = pluss::series::where(invalid, 0.0, values).cumsum(0);
        break;
      case RunningOp_::Product:
        result = pluss::series::where(invalid, 1.0, values).cumprod(0);
        break;
      case RunningOp_::Minimum:
        result = pluss::series::where(invalid, std::numeric_limits<double>::infinity(), values).cummin(0);
        break;
      case RunningOp_::Maximum:
        result = pluss::series::where(invalid, -std::numeric_limits<double>::infinity(), values).cummax(0);
        break;
    }
    auto out_valid = skip_nulls
                         ? valid
                         : valid.to(pluss::codem::ScalarType::Int64)
                               .cummin(0)
                               .to(pluss::codem::ScalarType::Bool);
    columns.emplace_back(src.names_[i], Shelf(result, out_valid));
  }
  PLUSS_CHECK(!columns.empty(), std::string(where) + ": no features");
  return DataFrame(std::move(columns), src.cases_);
}

RunningOp_ running_op_from_scan_(ScanStatistic statistic, std::string_view where) {
  switch (statistic) {
    case ScanStatistic::Sum:
      return RunningOp_::Sum;
    case ScanStatistic::Product:
      return RunningOp_::Product;
    case ScanStatistic::Minimum:
      return RunningOp_::Minimum;
    case ScanStatistic::Maximum:
      return RunningOp_::Maximum;
  }
  PLUSS_FAIL(std::string(where) + ": unsupported scan statistic");
}

DataFrame running_statistic_matrix_(const detail::DataFrameImpl& src,
                                    RunningOp_ op,
                                    std::int64_t axis,
                                    bool skip_nulls,
                                    std::string_view where) {
  const auto matrix = numeric_reduce_matrix_(src, where);
  auto values = matrix.values;
  auto valid = matrix.valid;
  if (valid.platform() != values.platform()) {
    valid = valid.to(values.platform());
  }
  const auto invalid = valid.logical_not();

  pluss::Series result = pluss::series::undefined();
  switch (op) {
    case RunningOp_::Sum:
      result = pluss::series::where(invalid, 0.0, values).cumsum(axis);
      break;
    case RunningOp_::Product:
      result = pluss::series::where(invalid, 1.0, values).cumprod(axis);
      break;
    case RunningOp_::Minimum:
      result = pluss::series::where(invalid, std::numeric_limits<double>::infinity(), values).cummin(axis);
      break;
    case RunningOp_::Maximum:
      result = pluss::series::where(invalid, -std::numeric_limits<double>::infinity(), values).cummax(axis);
      break;
  }

  auto out_valid = skip_nulls
                       ? valid
                       : valid.to(pluss::codem::ScalarType::Int64)
                             .cummin(axis)
                             .to(pluss::codem::ScalarType::Bool);
  return frame_from_matrix_(result, out_valid, matrix.names, src.cases_);
}

} // namespace

DataFrame DataFrame::abs() const {
  return delegate_numeric_shelves_(impl_ref_(), [](const Shelf& source) {
    return source.abs();
  });
}

DataFrame DataFrame::clip(double min_value, double max_value) const {
  return delegate_numeric_shelves_(impl_ref_(), [min_value, max_value](const Shelf& source) {
    return source.clip(min_value, max_value);
  });
}

DataFrame DataFrame::round(std::int64_t decimals) const {
  return delegate_numeric_shelves_(impl_ref_(), [decimals](const Shelf& source) {
    return source.round(decimals);
  });
}

DataFrame DataFrame::log() const {
  return delegate_numeric_shelves_(impl_ref_(), [](const Shelf& source) {
    return source.log();
  });
}

DataFrame DataFrame::exp() const {
  return delegate_numeric_shelves_(impl_ref_(), [](const Shelf& source) {
    return source.exp();
  });
}

// The element-wise maths of a Shelf, applied to every numeric feature; the other features are kept as they are.
#define PLUSS_DATAFRAME_MATH(method)                                                       \
  DataFrame DataFrame::method() const {                                                    \
    return delegate_numeric_shelves_(impl_ref_(), [](const Shelf& source) {                \
      return source.method();                                                              \
    });                                                                                    \
  }
PLUSS_DATAFRAME_MATH(sqrt)
PLUSS_DATAFRAME_MATH(sin)
PLUSS_DATAFRAME_MATH(cos)
PLUSS_DATAFRAME_MATH(tan)
PLUSS_DATAFRAME_MATH(asin)
PLUSS_DATAFRAME_MATH(acos)
PLUSS_DATAFRAME_MATH(atan)
PLUSS_DATAFRAME_MATH(sinh)
PLUSS_DATAFRAME_MATH(cosh)
PLUSS_DATAFRAME_MATH(tanh)
PLUSS_DATAFRAME_MATH(floor)
PLUSS_DATAFRAME_MATH(ceil)
PLUSS_DATAFRAME_MATH(trunc)
PLUSS_DATAFRAME_MATH(sign)
PLUSS_DATAFRAME_MATH(log10)
PLUSS_DATAFRAME_MATH(log2)
PLUSS_DATAFRAME_MATH(log1p)
PLUSS_DATAFRAME_MATH(expm1)
PLUSS_DATAFRAME_MATH(asinh)
PLUSS_DATAFRAME_MATH(acosh)
PLUSS_DATAFRAME_MATH(atanh)
PLUSS_DATAFRAME_MATH(reciprocal)
PLUSS_DATAFRAME_MATH(erf)
PLUSS_DATAFRAME_MATH(erfc)
PLUSS_DATAFRAME_MATH(lgamma)
PLUSS_DATAFRAME_MATH(sigmoid)
PLUSS_DATAFRAME_MATH(cbrt)
PLUSS_DATAFRAME_MATH(exp2)
PLUSS_DATAFRAME_MATH(logit)
PLUSS_DATAFRAME_MATH(frac)
#undef PLUSS_DATAFRAME_MATH

DataFrameView DataFrame::covar(const StatisticOptions& options, bool render) const {
  PLUSS_CHECK(options.ddof >= 0, "DataFrame::covar: ddof must be >= 0");
  PLUSS_CHECK(options.min_count >= 0, "DataFrame::covar: min_count must be >= 0");
  const auto& src = impl_ref_();
  // Numeric features on the CPU: every pair of features is read in two passes over its cells where they are (pairs side by side), with no
  // matrix of the features packed and no matrix products.
  {
    const auto picked = resolve_numeric_reduce_indices_(src, "DataFrame::covar");
    bool on_cpu = !picked.empty();
    for (const auto at : picked) on_cpu = on_cpu && src.columns_[at].as_series().platform() == pluss::codem::Platform::CPU;
    if (on_cpu) {
      const auto k = static_cast<std::int64_t>(picked.size());
      std::vector<std::pair<std::int64_t, std::int64_t>> pairs;
      for (std::int64_t i = 0; i < k; ++i) {
        for (std::int64_t j = i; j < k; ++j) pairs.emplace_back(i, j);
      }
      // The results are Series (plain buffers), so pairs can be written side by side: the covariances, whether each is known, and whether
      // the pair could be read where it is.
      auto covariance = pluss::series::full({k * k}, std::numeric_limits<double>::quiet_NaN(), pluss::codem::ScalarType::Float64);
      auto known = pluss::series::zeros({k * k}, pluss::codem::ScalarType::Bool);
      auto read = pluss::series::zeros({static_cast<std::int64_t>(pairs.size())}, pluss::codem::ScalarType::Bool);
      auto* cov_out = reinterpret_cast<double*>(covariance.raw_data());
      auto* known_out = reinterpret_cast<bool*>(known.raw_data());
      auto* read_out = reinterpret_cast<bool*>(read.raw_data());
      const auto work = [&](std::int64_t p) {
        const auto [i, j] = pairs[static_cast<std::size_t>(p)];
        const auto c = detail::covariance_of(src.columns_[picked[static_cast<std::size_t>(i)]], src.columns_[picked[static_cast<std::size_t>(j)]],
                                             options.ddof, options.min_count);
        if (!c) return;
        read_out[p] = true;
        for (const auto at : {i * k + j, j * k + i}) {
          cov_out[at] = c->value;
          known_out[at] = c->known;
        }
      };
      const auto npairs = static_cast<std::int64_t>(pairs.size());
      pluss::mic::for_each_piece(npairs, npairs * src.nrows_, src.nrows_, work);
      if (read.all().item<bool>()) {
        const auto names = reduce_names_(src, picked);
        std::vector<std::pair<std::string, Shelf>> columns;
        columns.reserve(picked.size());
        for (std::int64_t c = 0; c < k; ++c) {
          columns.emplace_back(names[static_cast<std::size_t>(c)],
                               Shelf(covariance.slice(0, c * k, (c + 1) * k).clone(), known.slice(0, c * k, (c + 1) * k).clone()));
        }
        return DataFrameView(DataFrame(std::move(columns), make_note_shelf(names)), render, "covar", title());
      }
    }
  }
  const auto matrix = numeric_reduce_matrix_(src, "DataFrame::covar");
  const auto dtype = matrix.values.scalar_type();
  const auto valid_numeric = matrix.valid.to(dtype);
  const auto feature_counts = valid_numeric.sum(0);
  const auto origins =
      pluss::series::where(matrix.valid.logical_not(), 0.0, matrix.values).sum(0) /
      feature_counts;
  const auto values =
      pluss::series::where(matrix.valid.logical_not(), 0.0,
                           (matrix.values - origins.reshape({1, static_cast<std::int64_t>(matrix.names.size())})));
  const auto transposed_values = values.transpose(0, 1);
  const auto transposed_valid = valid_numeric.transpose(0, 1);
  const auto counts = transposed_valid.matmul(valid_numeric);
  const auto left_sums = transposed_values.matmul(valid_numeric);
  const auto cross = transposed_values.matmul(values);
  const auto centered = cross - (left_sums * left_sums.transpose(0, 1) / counts);
  const auto covariance = detail::spread_ratio(centered, counts, options.ddof);
  const auto valid = counts.ge(static_cast<double>(options.min_count))
                         .logical_and(detail::spread_defined(counts, options.ddof));

  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(matrix.names.size());
  for (std::size_t i = 0; i < matrix.names.size(); ++i) {
    columns.emplace_back(
        matrix.names[i],
        Shelf(column_from_matrix_(covariance, static_cast<std::int64_t>(i)),
               column_from_matrix_(valid, static_cast<std::int64_t>(i))));
  }
  auto result = DataFrame(std::move(columns), make_note_shelf(matrix.names));
  return DataFrameView(std::move(result), render, "covar", title());
}

DataFrame DataFrame::percentiles(pluss::msharp::RangeView::Double points,
                                 std::int64_t min_count) const {
  PLUSS_CHECK(!points.empty(), "DataFrame::percentiles: expected at least one point");
  PLUSS_CHECK(min_count >= 0, "DataFrame::percentiles: min_count must be >= 0");
  std::vector<std::string> labels;
  labels.reserve(points.size());
  for (const auto point : points) {
    PLUSS_CHECK(point >= 0.0 && point <= 1.0,
                "DataFrame::percentiles: points must be in [0, 1]");
    labels.push_back(pluss::tils::OutputEngine::format("{}%", point * 100.0));
  }

  const auto& src = impl_ref_();
  std::vector<std::pair<std::string, Shelf>> columns;
  for (std::size_t i = 0; i < src.names_.size(); ++i) {
    const auto& source = src.columns_[i];
    if (source.kind() != ShelfKind::Series ||
        !is_numeric_series_type(source.as_series())) {
      continue;
    }
    columns.emplace_back(
        src.names_[i], source.percentiles(points, min_count));
  }
  PLUSS_CHECK(!columns.empty(), "DataFrame::percentiles: no numeric features");
  return DataFrame(std::move(columns), make_note_shelf(labels));
}

DataFrame DataFrame::mode(bool drop_nulls) const {
  const auto& src = impl_ref_();
  std::vector<std::pair<std::string, Shelf>> modes;
  std::int64_t output_size = 0;
  for (std::size_t i = 0; i < src.names_.size(); ++i) {
    const auto& source = src.columns_[i];
    if ((source.kind() == ShelfKind::Series &&
         is_numeric_series_type(source.as_series())) ||
        source.kind() == ShelfKind::Note ||
        source.kind() == ShelfKind::Timeline ||
        source.kind() == ShelfKind::Duration) {
      auto values = source.mode(drop_nulls);
      output_size = std::max(output_size, values.size());
      modes.emplace_back(src.names_[i], std::move(values));
    }
  }
  PLUSS_CHECK(!modes.empty(), "DataFrame::mode: no supported features");

  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(modes.size());
  for (auto& [name, values] : modes) {
    columns.emplace_back(name, pad_modes_(values, output_size));
  }
  std::vector<std::string> case_labels;
  case_labels.reserve(output_size);
  for (std::int64_t i = 0; i < output_size; ++i) {
    case_labels.push_back(pluss::tils::OutputEngine::format("mode_{}", i));
  }
  return DataFrame(std::move(columns), make_note_shelf(case_labels));
}

DataFrame DataFrame::rank(RankTieRule ties,
                          RankNullRule nulls,
                          bool ascending,
                          bool percentage) const {
  return delegate_numeric_shelves_(
      impl_ref_(), [&](const Shelf& source) {
        return source.rank(ties, nulls, ascending, percentage);
      });
}

Shelf DataFrame::skew(Axis axis, std::int64_t min_count) const {
  const auto normalized = normalize_reduce_axis_(axis, "DataFrame::skew");
  const auto& src = impl_ref_();
  if (normalized == 0) {
    return reduce_numeric_shelves_(
        src,
        [min_count](const Shelf& source) {
          return source.skew(min_count);
        },
        "DataFrame::skew");
  }
  const auto matrix = numeric_reduce_matrix_(src, "DataFrame::skew");
  auto counts = matrix.valid.to(matrix.values.scalar_type()).sum(normalized);
  auto values = pluss::series::where(matrix.valid.logical_not(), 0.0, matrix.values);
  auto means = values.sum(normalized) / counts;
  auto means_2d = normalized == 0
                      ? means.reshape({1, static_cast<std::int64_t>(matrix.names.size())})
                      : means.reshape({matrix.ncases, 1});
  auto centered = pluss::series::where(matrix.valid.logical_not(), 0.0, (matrix.values - means_2d));
  auto m2 = (centered * centered).sum(normalized) / counts;
  auto m3 = (centered * centered * centered).sum(normalized) / counts;
  auto skew = (m3 / (m2 * m2.sqrt())) *
              ((counts * (counts - 1.0)).sqrt() / (counts - 2.0));
  skew = pluss::series::where(m2.eq(0.0), 0.0, skew);
  auto valid = statistic_validity_(matrix, normalized, std::max<std::int64_t>(3, min_count));
  return labelled_statistic_(std::move(skew), std::move(valid), src, matrix, normalized);
}

Shelf DataFrame::kurtosis(Axis axis, std::int64_t min_count) const {
  const auto normalized = normalize_reduce_axis_(axis, "DataFrame::kurtosis");
  const auto& src = impl_ref_();
  if (normalized == 0) {
    return reduce_numeric_shelves_(
        src,
        [min_count](const Shelf& source) {
          return source.kurtosis(min_count);
        },
        "DataFrame::kurtosis");
  }
  const auto matrix = numeric_reduce_matrix_(src, "DataFrame::kurtosis");
  auto counts = matrix.valid.to(matrix.values.scalar_type()).sum(normalized);
  auto values = pluss::series::where(matrix.valid.logical_not(), 0.0, matrix.values);
  auto means = values.sum(normalized) / counts;
  auto means_2d = normalized == 0
                      ? means.reshape({1, static_cast<std::int64_t>(matrix.names.size())})
                      : means.reshape({matrix.ncases, 1});
  auto centered = pluss::series::where(matrix.valid.logical_not(), 0.0, (matrix.values - means_2d));
  auto m2 = (centered * centered).sum(normalized) / counts;
  auto m4 = (centered * centered * centered * centered).sum(normalized) / counts;
  auto raw_excess = m4 / (m2 * m2) - 3.0;
  auto kurt = ((counts - 1.0) /
               ((counts - 2.0) * (counts - 3.0))) *
              ((counts + 1.0) * raw_excess + 6.0);
  kurt = pluss::series::where(m2.eq(0.0), 0.0, kurt);
  auto valid = statistic_validity_(matrix, normalized, std::max<std::int64_t>(4, min_count));
  return labelled_statistic_(std::move(kurt), std::move(valid), src, matrix, normalized);
}

Shelf DataFrame::var(
    Axis axis,
    const StatisticOptions& options) const {
  const auto normalized =
      normalize_reduce_axis_(axis, "DataFrame::var");
  PLUSS_CHECK(options.ddof >= 0 && options.min_count >= 0,
              "DataFrame::var: ddof and min_count must be >= 0");
  const auto& src = impl_ref_();
  if (normalized == 0) {
    return reduce_numeric_shelves_(
        src,
        [&options](const Shelf& source) {
          return source.var(options);
        },
        "DataFrame::var");
  }
  const auto matrix =
      numeric_reduce_matrix_(src, "DataFrame::var");
  const auto counts =
      matrix.valid.to(matrix.values.scalar_type()).sum(normalized);
  const auto values =
      pluss::series::where(matrix.valid.logical_not(), 0.0, matrix.values);
  const auto means = values.sum(normalized) / counts;
  const auto centered =
      pluss::series::where(matrix.valid.logical_not(), 0.0, (matrix.values - means.reshape({matrix.ncases, 1})));
  const auto result = detail::spread_ratio((centered * centered).sum(normalized), counts, options.ddof);
  const auto valid = statistic_validity_(matrix, normalized, options.min_count)
                         .logical_and(detail::spread_defined(counts, options.ddof));
  return labelled_statistic_(
      result.clamp_min(0.0), valid, src, matrix, normalized);
}

Shelf DataFrame::std(
    Axis axis,
    const StatisticOptions& options) const {
  const auto result = var(axis, options);
  return Shelf(
             result.as_series().clamp_min(0.0).sqrt(),
             result.validity_mask())
      .caselbl(detail::display_labels(result));
}

Shelf DataFrame::se(Axis axis,
                     ErrorTarget target,
                     const StatisticOptions& options) const {
  PLUSS_CHECK(target == ErrorTarget::Mean,
              "DataFrame::se: only ErrorTarget::Mean is currently supported");
  const auto normalized = normalize_reduce_axis_(axis, "DataFrame::se");
  PLUSS_CHECK(options.ddof >= 0, "DataFrame::se: ddof must be >= 0");
  const auto& src = impl_ref_();
  if (normalized == 0) {
    return reduce_numeric_shelves_(
        src,
        [&options](const Shelf& source) {
          return source.se(ErrorTarget::Mean, options);
        },
        "DataFrame::se");
  }
  const auto matrix = numeric_reduce_matrix_(src, "DataFrame::se");
  auto counts = matrix.valid.to(matrix.values.scalar_type()).sum(normalized);
  auto values = pluss::series::where(matrix.valid.logical_not(), 0.0, matrix.values);
  auto means = values.sum(normalized) / counts;
  auto means_2d = normalized == 0
                      ? means.reshape({1, static_cast<std::int64_t>(matrix.names.size())})
                      : means.reshape({matrix.ncases, 1});
  auto centered = pluss::series::where(matrix.valid.logical_not(), 0.0, (matrix.values - means_2d));
  auto variance = detail::spread_ratio((centered * centered).sum(normalized), counts, options.ddof);
  auto error = variance.sqrt() / counts.sqrt();
  auto valid = statistic_validity_(matrix, normalized, options.min_count)
                   .logical_and(detail::spread_defined(counts, options.ddof));
  return labelled_statistic_(std::move(error), std::move(valid), src, matrix, normalized);
}

DataFrame DataFrame::scan(ScanStatistic statistic, bool skip_nulls) const {
  return scan(statistic, Axis::Case, skip_nulls);
}

DataFrame DataFrame::scan(ScanStatistic statistic, Axis axis, bool skip_nulls) const {
  const auto normalized = normalize_reduce_axis_(axis, "DataFrame::scan");
  const auto op = running_op_from_scan_(statistic, "DataFrame::scan");
  if (normalized == 0) {
    return running_statistic_(impl_ref_(), op, skip_nulls, "DataFrame::scan");
  }
  return running_statistic_matrix_(impl_ref_(), op, normalized, skip_nulls, "DataFrame::scan");
}

DataFrame DataFrame::cumsum(bool skip_nulls) const {
  return scan(ScanStatistic::Sum, skip_nulls);
}

DataFrame DataFrame::cumsum(Axis axis, bool skip_nulls) const {
  return scan(ScanStatistic::Sum, axis, skip_nulls);
}

DataFrame DataFrame::cumprod(bool skip_nulls) const {
  return scan(ScanStatistic::Product, skip_nulls);
}

DataFrame DataFrame::cumprod(Axis axis, bool skip_nulls) const {
  return scan(ScanStatistic::Product, axis, skip_nulls);
}

DataFrame DataFrame::cummin(bool skip_nulls) const {
  return scan(ScanStatistic::Minimum, skip_nulls);
}

DataFrame DataFrame::cummin(Axis axis, bool skip_nulls) const {
  return scan(ScanStatistic::Minimum, axis, skip_nulls);
}

DataFrame DataFrame::cummax(bool skip_nulls) const {
  return scan(ScanStatistic::Maximum, skip_nulls);
}

DataFrame DataFrame::cummax(Axis axis, bool skip_nulls) const {
  return scan(ScanStatistic::Maximum, axis, skip_nulls);
}

Shelf DataFrame::corr_with(const DataFrame& other,
                            CorrMethod method,
                            std::int64_t min_count) const {
  PLUSS_CHECK(min_count >= 1, "DataFrame::corr_with: min_count must be >= 1");
  const auto matched = match(
      other,
      FrameMatchOptions{
          .cases = FrameMatchRule::Common,
          .features = FrameMatchRule::Common,
          .repeated_cases = RepeatedCaseRule::PairInOrder});
  std::vector<std::string> names;
  std::vector<pluss::Series> values;
  std::vector<pluss::Series> valid;
  ShelfCorrMethod shelf_method = ShelfCorrMethod::Pearson;
  if (method == CorrMethod::Spearman) {
    shelf_method = ShelfCorrMethod::Spearman;
  } else if (method == CorrMethod::KendallTau) {
    shelf_method = ShelfCorrMethod::KendallTau;
  }
  for (const auto& name : matched.left.features()) {
    const auto left = matched.left.features(name);
    const auto right = matched.right.features(name);
    if (left.kind() != ShelfKind::Series || right.kind() != ShelfKind::Series ||
        !is_numeric_series_type(left.as_series()) ||
        !is_numeric_series_type(right.as_series())) {
      continue;
    }
    names.push_back(name);
    const auto correlated =
        left.corr_with(right, shelf_method, min_count);
    valid.push_back(correlated.shelf().notnull().as_series());
    values.push_back(correlated.as_series());
  }
  PLUSS_CHECK(!names.empty(), "DataFrame::corr_with: no common numeric features");
  auto output = pluss::series::pile(values, 0).reshape(
      {static_cast<std::int64_t>(values.size())});
  auto output_valid = pluss::series::pile(valid, 0).reshape(
      {static_cast<std::int64_t>(valid.size())});
  return Shelf(output, output_valid).caselbl(make_note_shelf(names));
}

DataFrame DataFrame::corr_with(pluss::msharp::RangeView::Of<DataFrame> others,
                               CorrMethod method,
                               std::int64_t min_count) const {
  PLUSS_CHECK(others.size() > 0, "DataFrame::corr_with: expected at least one comparison frame");
  std::vector<std::pair<std::string, Shelf>> columns;
  columns.reserve(others.size());
  for (std::size_t i = 0; i < others.size(); ++i) {
    columns.emplace_back(pluss::tils::OutputEngine::format("frame_{}", i), corr_with(others[i], method, min_count));
  }
  return DataFrame(std::move(columns));
}

DataFrame DataFrame::matmul(const DataFrame& other) const {
  const auto& left = impl_ref_();
  const auto& right = other.impl_ref_();
  const auto left_matrix = numeric_reduce_matrix_(left, "DataFrame::matmul(left)");
  const auto right_matrix = numeric_reduce_matrix_(right, "DataFrame::matmul(right)");
  PLUSS_CHECK(left_matrix.values.sizes()[1] == right_matrix.values.sizes()[0],
              "DataFrame::matmul: left feature count must equal right case count");
  PLUSS_CHECK(left_matrix.valid.all().item<bool>() &&
                  right_matrix.valid.all().item<bool>(),
              "DataFrame::matmul: null values are not supported");
  auto result = left_matrix.values.matmul(right_matrix.values);
  auto valid = pluss::series::ones(
      result.sizes(), pluss::codem::ScalarType::Bool, result.platform());
  return frame_from_matrix_(
      result, valid, right_matrix.names, left.cases_);
}

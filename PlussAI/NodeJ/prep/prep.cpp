#include "pluss/detail/portable_random.h"
#include "pluss/ai/nodej/prep.h"
#include "../core/dtype.h"
#include "pluss/table/table.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace pluss::ai::nodej::prep {
namespace {

struct DenseMatrix {
  std::vector<double> values{};
  std::int64_t sample_count = 0;
  std::int64_t feature_count = 0;
  ObservationLayout layout = ObservationLayout::Rows;
  Platform original_platform = pluss::pCPU;
  ScalarType original_dtype = ScalarType::Float64;
};

[[nodiscard]] Config prep_work_config() {
  return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
}

[[nodiscard]] std::size_t offset(const DenseMatrix& matrix, std::int64_t sample_idx, std::int64_t feature_idx) {
  if (matrix.layout == ObservationLayout::Rows) {
    return static_cast<std::size_t>(sample_idx * matrix.feature_count + feature_idx);
  }
  return static_cast<std::size_t>(feature_idx * matrix.sample_count + sample_idx);
}

[[nodiscard]] StatusOr<DenseMatrix> to_dense(const FeatureBatch& batch, const char* where) {
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<DenseMatrix>(std::move(check));
  if (batch.x.dim() != 2) {
    return StatusOr<DenseMatrix>(Status::shape_mismatch(std::string(where) + " requires rank-2 feature matrices."));
  }

  DenseMatrix matrix{};
  matrix.layout = batch.layout;
  matrix.sample_count = batch.sample_count();
  matrix.feature_count = batch.feature_count();
  matrix.original_platform = batch.x.platform();
  matrix.original_dtype = batch.x.scalar_type();

  // host<double>() needs host-resident data regardless of where batch.x
  // lives, so the platform move must happen together with the dtype cast --
  // batch.x.to(ScalarType::Float64) alone would try to cast in place on
  // whatever platform batch.x is already on, which throws on MPS (Float64
  // is unsupported there). from_dense() below already moves the result back
  // to matrix.original_platform/original_dtype, so accepting any input
  // platform here is the intended contract, not new behavior.
  const Series x64 = batch.x.to(pluss::pCPU, ScalarType::Float64);
  matrix.values = x64.host<double>().array().data;
  if (static_cast<std::int64_t>(matrix.values.size()) != matrix.sample_count * matrix.feature_count) {
    return StatusOr<DenseMatrix>(
        Status::shape_mismatch(std::string(where) + " expects contiguous 2D feature storage with matching element count."));
  }
  return StatusOr<DenseMatrix>(std::move(matrix));
}

[[nodiscard]] Series from_dense(const DenseMatrix& matrix, std::vector<double> values, std::int64_t out_feature_count) {
  std::vector<std::int64_t> shape =
      matrix.layout == ObservationLayout::Rows
          ? std::vector<std::int64_t>{matrix.sample_count, out_feature_count}
          : std::vector<std::int64_t>{out_feature_count, matrix.sample_count};
  Series out = pluss::make_series(std::move(values), shape, prep_work_config());
  return out.to(matrix.original_platform, matrix.original_dtype);
}

[[nodiscard]] Series from_dense_like(const DenseMatrix& matrix, std::vector<double> values) {
  return from_dense(matrix, std::move(values), matrix.feature_count);
}

// The features as [samples, features] in the type they compute in, where they already are.
struct Table {
  Series x{};
  ObservationLayout layout = ObservationLayout::Rows;
  ScalarType original = ScalarType::Float64;
  std::int64_t samples = 0;
  std::int64_t features = 0;
};

[[nodiscard]] StatusOr<Table> to_table(const FeatureBatch& batch, const char* where) {
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<Table>(std::move(check));
  if (batch.x.dim() != 2) {
    return StatusOr<Table>(Status::shape_mismatch(std::string(where) + " requires rank-2 feature matrices."));
  }
  Table table{};
  table.layout = batch.layout;
  table.original = batch.x.scalar_type();
  table.samples = batch.sample_count();
  table.features = batch.feature_count();
  const Series typed = batch.x.to(::pluss::ai::compute_type(batch.x));
  table.x = batch.layout == ObservationLayout::Rows ? typed : typed.transpose(0, 1).contiguous();
  return StatusOr<Table>(std::move(table));
}

// A [samples, features] result back in the shape and type the caller gave.
[[nodiscard]] Series from_table(const Table& table, const Series& rows) {
  const Series laid = table.layout == ObservationLayout::Rows ? rows : rows.transpose(0, 1).contiguous();
  return laid.to(table.original);
}

// The values that are not NaN, and how many there are in each feature.
[[nodiscard]] Series seen_in(const Series& x) { return x.isnan().logical_not(); }

// Quantile q of each feature's values that are not NaN, as the sorted-position interpolation of a single column.
[[nodiscard]] Series column_quantile(const Series& x, const Series& seen, const Series& count, double q) {
  const Series sorted = pluss::series::where(seen, x, pluss::series::full_like(x, std::numeric_limits<double>::infinity()))
                            .sort(0, false, false);
  const Series position = (count.clamp_min(1.0) - 1.0) * q;
  const Series low = position.floor();
  const Series high = position.ceil();
  const Series fraction = position - low;
  const std::int64_t features = x.size(1);
  const Series at_low = sorted.gather(0, low.to(ScalarType::Int64).reshape({1, features})).reshape({features});
  const Series at_high = sorted.gather(0, high.to(ScalarType::Int64).reshape({1, features})).reshape({features});
  return pluss::series::where(low.eq(high), at_low, at_low * (fraction * -1.0 + 1.0) + at_high * fraction);
}

// The most frequent value of one feature among those that are not NaN (the smaller on a tie), or the fallback.
[[nodiscard]] Series column_mode(const Series& column, const Series& seen, double fallback) {
  const std::int64_t kept = seen.to(ScalarType::Int64).sum().item<std::int64_t>();
  if (kept == 0) return pluss::series::full_like(column.slice(0, 0, 1), fallback);
  const Series sorted =
      pluss::series::where(seen, column, pluss::series::full_like(column, std::numeric_limits<double>::infinity()))
          .sort(0, false, false)
          .slice(0, 0, kept);
  const Series values = sorted.unique(true);
  const Series same = sorted.reshape({kept, 1}).eq(values.reshape({1, values.numel()}));
  const Series counts = same.to(ScalarType::Int64).sum(0, false);
  return values.gather(0, counts.argmax(0, true));
}

// Inverse normal distribution, Acklam's approximation, on every element.
[[nodiscard]] Series normal_quantile_of(const Series& p) {
  constexpr double a[] = {-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02,
                          1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00};
  constexpr double b[] = {-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02,
                          6.680131188771972e+01, -1.328068155288572e+01};
  constexpr double c[] = {-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00,
                          -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00};
  constexpr double d[] = {7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00, 3.754408661907416e+00};
  constexpr double p_low = 0.02425;
  constexpr double p_high = 1.0 - p_low;

  const Series inside = p.gt(0.0).logical_and(p.lt(1.0));
  const Series safe = pluss::series::where(inside, p, pluss::series::full_like(p, 0.5));
  const Series lower = safe.lt(p_low);
  const Series upper = safe.gt(p_high);

  const Series tail_p = pluss::series::where(upper, safe * -1.0 + 1.0, safe);
  const Series q_tail = (pluss::series::where(lower.logical_or(upper), tail_p, pluss::series::full_like(p, 0.5)).log() * -2.0).sqrt();
  const Series numerator = (((((q_tail * c[0] + c[1]) * q_tail + c[2]) * q_tail + c[3]) * q_tail + c[4]) * q_tail + c[5]);
  const Series denominator = ((((q_tail * d[0] + d[1]) * q_tail + d[2]) * q_tail + d[3]) * q_tail + 1.0);
  const Series tail = numerator / denominator;

  const Series q = safe - 0.5;
  const Series r = q * q;
  const Series centre = (((((r * a[0] + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q /
                        (((((r * b[0] + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0);

  const Series value = pluss::series::where(lower, tail, pluss::series::where(upper, tail * -1.0, centre));
  const Series infinity = pluss::series::full_like(p, std::numeric_limits<double>::infinity());
  return pluss::series::where(inside, value, pluss::series::where(p.le(0.0), infinity * -1.0, infinity));
}

[[nodiscard]] Series yeo_johnson_of(const Series& x, const Series& lambda) {
  const Series zero = pluss::series::zeros_like(x);
  const Series positive = x.ge(0.0);
  const Series near_zero = lambda.abs().le(1e-12);
  const Series near_two = (lambda - 2.0).abs().le(1e-12);
  const Series safe_lambda = pluss::series::where(near_zero, pluss::series::ones_like(lambda), lambda);
  const Series safe_other = pluss::series::where(near_two, pluss::series::ones_like(lambda), lambda * -1.0 + 2.0);
  const Series up = pluss::series::where(positive, x, zero);
  const Series down = pluss::series::where(positive, zero, x * -1.0);
  const Series above = pluss::series::where(near_zero, up.log1p(), ((up + 1.0).log() * safe_lambda).exp().sub(1.0) / safe_lambda);
  const Series below = pluss::series::where(near_two, down.log1p() * -1.0,
                                            (((down + 1.0).log() * safe_other).exp().sub(1.0) / safe_other) * -1.0);
  return pluss::series::where(positive, above, below);
}

[[nodiscard]] Series box_cox_of(const Series& x, const Series& lambda) {
  const Series near_zero = lambda.abs().le(1e-12);
  const Series safe_lambda = pluss::series::where(near_zero, pluss::series::ones_like(lambda), lambda);
  return pluss::series::where(near_zero, x.log(), (x.log() * safe_lambda).exp().sub(1.0) / safe_lambda);
}

// One feature predicted from the others by the fitted line, in the places where it was missing.
[[nodiscard]] Series refill_feature(const Series& matrix, const Series& missing, const Series& coefs, const Series& intercept,
                                    const Series& solved, std::int64_t feature) {
  const std::int64_t features = matrix.size(1);
  const Series column_mask = pluss::series::eye(features, features, config_like(matrix)).select(0, feature).reshape({1, features});
  const Series prediction = matrix.matmul(coefs.select(0, feature).reshape({features, 1})) + intercept.select(0, feature);
  const Series replace = missing.logical_and(column_mask.gt(0.0)).logical_and(solved.select(0, feature).gt(0.0));
  return pluss::series::where(replace, prediction.expand({matrix.size(0), features}), matrix);
}

[[nodiscard]] std::vector<double> feature_non_missing(const DenseMatrix& matrix, std::int64_t feature_idx) {
  std::vector<double> values{};
  values.reserve(static_cast<std::size_t>(matrix.sample_count));
  for (std::int64_t i = 0; i < matrix.sample_count; ++i) {
    const double v = matrix.values[offset(matrix, i, feature_idx)];
    if (!std::isnan(v)) values.push_back(v);
  }
  return values;
}

[[nodiscard]] double quantile(std::vector<double> values, double q) {
  std::sort(values.begin(), values.end());
  if (values.size() == 1) return values.front();

  const double pos = q * static_cast<double>(values.size() - 1);
  const auto lo = static_cast<std::size_t>(std::floor(pos));
  const auto hi = static_cast<std::size_t>(std::ceil(pos));
  if (lo == hi) return values[lo];
  const double t = pos - static_cast<double>(lo);
  return values[lo] * (1.0 - t) + values[hi] * t;
}

[[nodiscard]] double most_frequent(const std::vector<double>& values, double fallback) {
  if (values.empty()) return fallback;

  std::unordered_map<std::uint64_t, std::int64_t> counts{};
  counts.reserve(values.size());

  for (double value : values) {
    if (value == 0.0) value = 0.0; // normalize signed zero
    const std::uint64_t key = std::bit_cast<std::uint64_t>(value);
    ++counts[key];
  }

  std::int64_t best_count = -1;
  double best_value = fallback;
  for (const auto& [key, count] : counts) {
    const double value = std::bit_cast<double>(key);
    if (count > best_count || (count == best_count && value < best_value)) {
      best_count = count;
      best_value = value;
    }
  }
  return best_value;
}

[[nodiscard]] Status validate_range(double low, double high, const char* where) {
  if (!std::isfinite(low) || !std::isfinite(high) || !(high > low)) {
    return Status::invalid_argument(std::string(where) + " requires finite bounds with upper > lower.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_quantiles(double low, double high, const char* where) {
  if (!std::isfinite(low) || !std::isfinite(high) || !(low >= 0.0 && high <= 1.0 && low < high)) {
    return Status::invalid_argument(std::string(where) + " requires quantiles in [0,1] with lower < upper.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_floor(double value, const char* where) {
  if (!std::isfinite(value) || !(value > 0.0)) {
    return Status::invalid_argument(std::string(where) + " requires a positive finite floor.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_max_categories(std::int64_t value, const char* where) {
  if (value < 0) {
    return Status::invalid_argument(std::string(where) + " requires max_categories >= 0.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_unit_interval(double value, const char* where) {
  if (!std::isfinite(value) || value < 0.0 || value > 1.0) {
    return Status::invalid_argument(std::string(where) + " requires a finite value in [0,1].");
  }
  return Status::success();
}

[[nodiscard]] std::uint64_t key_for_value(double value) {
  if (value == 0.0) value = 0.0; // normalize signed zero
  return std::bit_cast<std::uint64_t>(value);
}

[[nodiscard]] std::size_t out_offset(ObservationLayout layout,
                                     std::int64_t sample_count,
                                     std::int64_t encoded_features,
                                     std::int64_t sample_idx,
                                     std::int64_t encoded_feature_idx) {
  if (layout == ObservationLayout::Rows) {
    return static_cast<std::size_t>(sample_idx * encoded_features + encoded_feature_idx);
  }
  return static_cast<std::size_t>(encoded_feature_idx * sample_count + sample_idx);
}

[[nodiscard]] Status validate_trained_input(bool trained,
                                            ObservationLayout expected_layout,
                                            std::int64_t expected_features,
                                            const FeatureBatch& batch,
                                            const char* where) {
  if (!trained) return Status::precondition(std::string(where) + " requires learn() before map().");
  Status check = validate_features(batch);
  if (!check.ok()) return check;
  if (batch.layout != expected_layout) {
    return Status::shape_mismatch(std::string(where) + " layout mismatch with fitted transformer.");
  }
  if (batch.feature_count() != expected_features) {
    return Status::shape_mismatch(std::string(where) + " feature count mismatch with fitted transformer.");
  }
  return Status::success();
}

[[nodiscard]] Config index_config_on(::pluss::Platform platform) {
  return Config{}.with_dtype(ScalarType::Int64).with_platform(platform);
}

[[nodiscard]] Series make_index_series(std::vector<std::int64_t> ids, ::pluss::Platform platform) {
  return pluss::make_series(std::move(ids), {static_cast<std::int64_t>(ids.size())}, index_config_on(platform));
}

[[nodiscard]] StatusOr<std::vector<std::int64_t>> normalized_feature_route(const std::vector<std::int64_t>& route,
                                                                           std::int64_t feature_count,
                                                                           std::int64_t stage_index,
                                                                           const char* where) {
  if (route.empty()) {
    return StatusOr<std::vector<std::int64_t>>(
        Status::invalid_argument(std::string(where) + " stage " + std::to_string(stage_index)
                                 + " requires a non-empty feature route."));
  }
  std::vector<std::int64_t> sorted = route;
  std::sort(sorted.begin(), sorted.end());
  if (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) {
    return StatusOr<std::vector<std::int64_t>>(
        Status::invalid_argument(std::string(where) + " stage " + std::to_string(stage_index)
                                 + " route contains duplicate feature indices."));
  }
  for (std::int64_t idx : sorted) {
    if (idx < 0 || idx >= feature_count) {
      return StatusOr<std::vector<std::int64_t>>(
          Status::shape_mismatch(std::string(where) + " stage " + std::to_string(stage_index)
                                 + " route index out of range for current feature count."));
    }
  }
  return StatusOr<std::vector<std::int64_t>>(std::move(sorted));
}

[[nodiscard]] StatusOr<FeatureBatch> select_routed_features(const FeatureBatch& batch,
                                                            const std::vector<std::int64_t>& route,
                                                            std::int64_t stage_index,
                                                            const char* where) {
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<FeatureBatch>(std::move(check));
  if (route.empty()) {
    return StatusOr<FeatureBatch>(
        Status::invalid_argument(std::string(where) + " stage " + std::to_string(stage_index) + " has an empty route."));
  }

  FeatureBatch out = batch;
  const Series idx = make_index_series(route, batch.x.platform());
  if (batch.layout == ObservationLayout::Rows) {
    out.x = batch.x.index_select(1, idx);
  } else {
    out.x = batch.x.index_select(0, idx);
  }
  check = validate_features(out);
  if (!check.ok()) {
    return StatusOr<FeatureBatch>(
        Status::shape_mismatch(std::string(where) + " stage " + std::to_string(stage_index)
                               + " could not select routed feature subset."));
  }
  return StatusOr<FeatureBatch>(std::move(out));
}

[[nodiscard]] StatusOr<FeatureBatch> mapped_batch_checked(const Series& mapped,
                                                          ObservationLayout layout,
                                                          std::int64_t expected_samples,
                                                          std::int64_t stage_index,
                                                          const char* where) {
  FeatureBatch out{
      .x = mapped,
      .layout = layout,
  };
  Status check = validate_features(out);
  if (!check.ok()) {
    return StatusOr<FeatureBatch>(Status::shape_mismatch(
        std::string(where) + " stage " + std::to_string(stage_index) + " emitted invalid feature shape."));
  }
  if (out.sample_count() != expected_samples) {
    return StatusOr<FeatureBatch>(Status::shape_mismatch(
        std::string(where) + " stage " + std::to_string(stage_index) + " changed sample count."));
  }
  return StatusOr<FeatureBatch>(std::move(out));
}

[[nodiscard]] StatusOr<FeatureBatch> single_feature_batch_from_shelf(const pluss::table::Shelf& shelf,
                                                                       const char* where) {
  if (!shelf.defined()) {
    return StatusOr<FeatureBatch>(Status::invalid_argument(std::string(where) + " requires a defined Shelf."));
  }
  const std::int64_t rows = shelf.size();
  if (rows <= 0) {
    return StatusOr<FeatureBatch>(Status::shape_mismatch(std::string(where) + " requires at least one row."));
  }

  Series feature = pluss::series::undefined();
  switch (shelf.kind()) {
    case pluss::table::ShelfKind::Series: {
      feature = shelf.as_series().to(ScalarType::Float64);
      break;
    }
    case pluss::table::ShelfKind::Note: {
      constexpr std::uint64_t fnv_offset = 1469598103934665603ULL;
      constexpr std::uint64_t fnv_prime = 1099511628211ULL;
      std::vector<double> hashed(static_cast<std::size_t>(rows), std::numeric_limits<double>::quiet_NaN());
      for (std::int64_t i = 0; i < rows; ++i) {
        if (!pluss::table::detail::valid_at(shelf, i)) continue;
        std::uint64_t h = fnv_offset;
        const std::string_view token = shelf.as_note().at(i);
        for (unsigned char ch : token) {
          h ^= static_cast<std::uint64_t>(ch);
          h *= fnv_prime;
        }
        const std::uint32_t lane = static_cast<std::uint32_t>((h ^ (h >> 32)) & 0x7FFFFFFFULL);
        hashed[static_cast<std::size_t>(i)] = static_cast<double>(lane);
      }
      feature = pluss::make_series(std::move(hashed), {rows}, prep_work_config());
      break;
    }
    case pluss::table::ShelfKind::Timeline: {
      const pluss::table::Shelf casted = shelf.cast().series();
      feature = casted.as_series().to(ScalarType::Float64);
      break;
    }
    default: {
      return StatusOr<FeatureBatch>(
          Status::invalid_argument(std::string(where) + " supports only Series/Note/Timeline Shelf kinds."));
    }
  }

  if (!feature.defined() || feature.numel() != rows) {
    return StatusOr<FeatureBatch>(
        Status::shape_mismatch(std::string(where) + " expected a 1D-compatible Shelf column."));
  }
  feature = feature.reshape({rows});

  if (pluss::table::detail::has_mask(shelf)) {
    auto host = feature.to(pluss::pCPU, ScalarType::Float64).items<double>();
    bool touched = false;
    for (std::int64_t i = 0; i < rows; ++i) {
      if (!pluss::table::detail::valid_at(shelf, i)) {
        host[static_cast<std::size_t>(i)] = std::numeric_limits<double>::quiet_NaN();
        touched = true;
      }
    }
    if (touched) {
      const Series fixed = pluss::make_series(std::move(host), {rows}, prep_work_config());
      feature = fixed.to(feature.platform(), ScalarType::Float64);
    }
  }

  FeatureBatch batch{
      .x = feature.reshape({rows, 1}),
      .layout = ObservationLayout::Rows,
  };
  return StatusOr<FeatureBatch>(std::move(batch));
}

[[nodiscard]] Status validate_neighbors(std::int64_t value, const char* where) {
  if (value <= 0) {
    return Status::invalid_argument(std::string(where) + " requires neighbors > 0.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_rounds(std::int64_t value, const char* where) {
  if (value <= 0) {
    return Status::invalid_argument(std::string(where) + " requires rounds > 0.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_grid(std::int64_t value, const char* where) {
  if (value < 2) {
    return Status::invalid_argument(std::string(where) + " requires lambda_grid >= 2.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_estimators(std::int64_t value, const char* where) {
  if (value <= 0) {
    return Status::invalid_argument(std::string(where) + " requires estimators > 0.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_max_samples(std::int64_t value, const char* where) {
  if (value <= 0) {
    return Status::invalid_argument(std::string(where) + " requires max_samples > 0.");
  }
  return Status::success();
}

[[nodiscard]] Status validate_max_features_ratio(double value, const char* where) {
  if (!std::isfinite(value) || !(value > 0.0 && value <= 1.0)) {
    return Status::invalid_argument(std::string(where) + " requires max_features_ratio in (0, 1].");
  }
  return Status::success();
}

[[nodiscard]] Status validate_contamination(double value, const char* where) {
  if (!std::isfinite(value) || !(value > 0.0 && value <= 0.5)) {
    return Status::invalid_argument(std::string(where) + " requires contamination in (0, 0.5].");
  }
  return Status::success();
}

[[nodiscard]] std::uint64_t splitmix64(std::uint64_t x) {
  x += 0x9e3779b97f4a7c15ULL;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
  return x ^ (x >> 31);
}

[[nodiscard]] std::uint64_t compose_seed(const RandomState& random) {
  if (random.deterministic) return random.seed;
  std::random_device rd;
  const std::uint64_t rd_seed = (static_cast<std::uint64_t>(rd()) << 32) ^ static_cast<std::uint64_t>(rd());
  return splitmix64(rd_seed ^ random.seed);
}

template <class URBG>
void shuffle_indices(std::vector<std::int64_t>& indices, URBG& rng) {
  if (indices.size() < 2) return;
  for (std::size_t i = indices.size(); i > 1; --i) {
    const std::size_t j = static_cast<std::size_t>(::pluss::detail::portable_below(rng, static_cast<std::uint64_t>(i)));
    std::swap(indices[i - 1], indices[j]);
  }
}

class NumpyRandomState final {
 public:
  explicit NumpyRandomState(std::uint32_t seed) : mt_(seed) {}

  [[nodiscard]] std::uint32_t rand_u32() { return mt_(); }

  [[nodiscard]] double rand_double01() {
    // Match NumPy RandomState.random_sample implementation (randomkit rk_double).
    // Consumes two uint32 draws to produce one uniform [0,1) double.
    const std::uint64_t a = static_cast<std::uint64_t>(rand_u32() >> 5);
    const std::uint64_t b = static_cast<std::uint64_t>(rand_u32() >> 6);
    return (static_cast<double>(a) * 67108864.0 + static_cast<double>(b)) * (1.0 / 9007199254740992.0);
  }

  [[nodiscard]] std::int64_t randint_exclusive(std::int64_t high_exclusive) {
    if (high_exclusive <= 0) return 0;
    return static_cast<std::int64_t>(rk_interval_(static_cast<std::uint32_t>(high_exclusive - 1)));
  }

  [[nodiscard]] std::int64_t randint_range(std::int64_t low, std::int64_t high_exclusive) {
    return low + randint_exclusive(high_exclusive - low);
  }

 private:
  [[nodiscard]] std::uint32_t rk_interval_(std::uint32_t max_inclusive) {
    // Match NumPy RandomState randint path (randomkit rk_interval).
    std::uint32_t mask = max_inclusive;
    mask |= mask >> 1;
    mask |= mask >> 2;
    mask |= mask >> 4;
    mask |= mask >> 8;
    mask |= mask >> 16;
    for (;;) {
      const std::uint32_t value = rand_u32() & mask;
      if (value <= max_inclusive) return value;
    }
  }

  std::mt19937 mt_;
};

[[nodiscard]] std::uint32_t sklearn_rand_r(std::uint32_t& seed) {
  // Match sklearn.utils._random.our_rand_r
  constexpr std::uint32_t kDefaultSeed = 1u;
  constexpr std::uint32_t kRandRMax = 2147483647u;
  if (seed == 0u) seed = kDefaultSeed;
  seed ^= static_cast<std::uint32_t>(seed << 13);
  seed ^= static_cast<std::uint32_t>(seed >> 17);
  seed ^= static_cast<std::uint32_t>(seed << 5);
  return seed % (static_cast<std::uint64_t>(kRandRMax) + 1u);
}

[[nodiscard]] std::int64_t sklearn_rand_int(std::int64_t low,
                                            std::int64_t high_exclusive,
                                            std::uint32_t& seed) {
  if (high_exclusive <= low) return low;
  const auto span = static_cast<std::uint64_t>(high_exclusive - low);
  return low + static_cast<std::int64_t>(sklearn_rand_r(seed) % span);
}

[[nodiscard]] double sklearn_rand_uniform(double low, double high, std::uint32_t& seed) {
  constexpr double kRandRMax = 2147483647.0;
  return ((high - low) * static_cast<double>(sklearn_rand_r(seed)) / kRandRMax) + low;
}

[[nodiscard]] std::vector<std::int64_t> random_permutation_prefix(std::int64_t n_population,
                                                                  std::int64_t n_samples,
                                                                  NumpyRandomState& rng) {
  std::vector<std::int64_t> out(static_cast<std::size_t>(n_population));
  std::iota(out.begin(), out.end(), std::int64_t{0});
  for (std::int64_t i = n_population - 1; i > 0; --i) {
    const std::int64_t j = rng.randint_exclusive(i + 1);
    std::swap(out[static_cast<std::size_t>(i)], out[static_cast<std::size_t>(j)]);
  }
  out.resize(static_cast<std::size_t>(n_samples));
  return out;
}

[[nodiscard]] std::vector<std::int64_t> sample_without_replacement(std::int64_t n_population,
                                                                   std::int64_t n_samples,
                                                                   NumpyRandomState& rng) {
  n_samples = std::clamp<std::int64_t>(n_samples, 0, n_population);
  if (n_samples <= 0) return {};
  if (n_samples >= n_population) {
    std::vector<std::int64_t> all(static_cast<std::size_t>(n_population));
    std::iota(all.begin(), all.end(), std::int64_t{0});
    return all;
  }

  // Match sklearn.utils.random.sample_without_replacement(..., method="auto")
  const double ratio = n_population == 0 ? 1.0 : (static_cast<double>(n_samples) / static_cast<double>(n_population));
  if (ratio > 0.01 && ratio < 0.99) {
    return random_permutation_prefix(n_population, n_samples, rng);
  }

  if (ratio < 0.2) {
    std::unordered_set<std::int64_t> selected{};
    selected.reserve(static_cast<std::size_t>(n_samples * 2));
    std::vector<std::int64_t> out{};
    out.reserve(static_cast<std::size_t>(n_samples));
    for (std::int64_t i = 0; i < n_samples; ++i) {
      std::int64_t j = rng.randint_exclusive(n_population);
      while (selected.find(j) != selected.end()) {
        j = rng.randint_exclusive(n_population);
      }
      selected.insert(j);
      out.push_back(j);
    }
    return out;
  }

  // Reservoir sampling branch.
  std::vector<std::int64_t> out(static_cast<std::size_t>(n_samples));
  for (std::int64_t i = 0; i < n_samples; ++i) {
    out[static_cast<std::size_t>(i)] = i;
  }
  for (std::int64_t i = n_samples; i < n_population; ++i) {
    const std::int64_t j = rng.randint_exclusive(i + 1);
    if (j < n_samples) {
      out[static_cast<std::size_t>(j)] = i;
    }
  }
  return out;
}

[[nodiscard]] std::int64_t randint_max_int(NumpyRandomState& rng) {
  // sklearn BaseBagging uses MAX_INT = np.iinfo(np.int32).max as exclusive upper bound.
  constexpr std::int64_t kMaxIntExclusive = 2147483647LL;
  return rng.randint_exclusive(kMaxIntExclusive);
}

[[nodiscard]] double average_isolation_path_length(std::int64_t n) {
  if (n <= 1) return 0.0;
  if (n == 2) return 1.0;
  constexpr double gamma = 0.5772156649015328606; // Euler-Mascheroni
  const double nd = static_cast<double>(n);
  return 2.0 * (std::log(nd - 1.0) + gamma) - (2.0 * (nd - 1.0) / nd);
}

[[nodiscard]] double normal_quantile(double p) {
  // Acklam inverse-normal approximation.
  constexpr double a1 = -3.969683028665376e+01;
  constexpr double a2 = 2.209460984245205e+02;
  constexpr double a3 = -2.759285104469687e+02;
  constexpr double a4 = 1.383577518672690e+02;
  constexpr double a5 = -3.066479806614716e+01;
  constexpr double a6 = 2.506628277459239e+00;

  constexpr double b1 = -5.447609879822406e+01;
  constexpr double b2 = 1.615858368580409e+02;
  constexpr double b3 = -1.556989798598866e+02;
  constexpr double b4 = 6.680131188771972e+01;
  constexpr double b5 = -1.328068155288572e+01;

  constexpr double c1 = -7.784894002430293e-03;
  constexpr double c2 = -3.223964580411365e-01;
  constexpr double c3 = -2.400758277161838e+00;
  constexpr double c4 = -2.549732539343734e+00;
  constexpr double c5 = 4.374664141464968e+00;
  constexpr double c6 = 2.938163982698783e+00;

  constexpr double d1 = 7.784695709041462e-03;
  constexpr double d2 = 3.224671290700398e-01;
  constexpr double d3 = 2.445134137142996e+00;
  constexpr double d4 = 3.754408661907416e+00;

  constexpr double p_low = 0.02425;
  constexpr double p_high = 1.0 - p_low;

  if (p <= 0.0) return -std::numeric_limits<double>::infinity();
  if (p >= 1.0) return std::numeric_limits<double>::infinity();

  if (p < p_low) {
    const double q = std::sqrt(-2.0 * std::log(p));
    return (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6)
           / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }
  if (p > p_high) {
    const double q = std::sqrt(-2.0 * std::log(1.0 - p));
    return -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6)
           / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }

  const double q = p - 0.5;
  const double r = q * q;
  return (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q
         / (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
}

[[nodiscard]] double yeo_johnson_value(double x, double lambda) {
  if (x >= 0.0) {
    if (std::abs(lambda) <= 1e-12) return std::log1p(x);
    return (std::pow(x + 1.0, lambda) - 1.0) / lambda;
  }
  if (std::abs(lambda - 2.0) <= 1e-12) return -std::log1p(-x);
  return -(std::pow(1.0 - x, 2.0 - lambda) - 1.0) / (2.0 - lambda);
}

[[nodiscard]] double box_cox_value(double x, double lambda) {
  if (std::abs(lambda) <= 1e-12) return std::log(x);
  return (std::pow(x, lambda) - 1.0) / lambda;
}

[[nodiscard]] double feature_cdf(const std::vector<double>& sorted, double value) {
  if (sorted.empty()) return std::numeric_limits<double>::quiet_NaN();
  if (sorted.size() == 1) return 0.5;
  const auto lo_it = std::lower_bound(sorted.begin(), sorted.end(), value);
  const auto hi_it = std::upper_bound(sorted.begin(), sorted.end(), value);
  const std::int64_t lo = static_cast<std::int64_t>(std::distance(sorted.begin(), lo_it));
  const std::int64_t hi = static_cast<std::int64_t>(std::distance(sorted.begin(), hi_it));
  const double rank = 0.5 * static_cast<double>(lo + hi);
  return std::clamp(rank / static_cast<double>(sorted.size()), 0.0, 1.0);
}

[[nodiscard]] bool solve_linear_system(std::vector<double>& a, std::vector<double>& b, std::int64_t n) {
  for (std::int64_t col = 0; col < n; ++col) {
    std::int64_t pivot = col;
    double best = std::abs(a[static_cast<std::size_t>(col * n + col)]);
    for (std::int64_t r = col + 1; r < n; ++r) {
      const double v = std::abs(a[static_cast<std::size_t>(r * n + col)]);
      if (v > best) {
        best = v;
        pivot = r;
      }
    }
    if (!(best > 0.0) || !std::isfinite(best)) return false;
    if (pivot != col) {
      for (std::int64_t c = col; c < n; ++c) {
        std::swap(a[static_cast<std::size_t>(col * n + c)], a[static_cast<std::size_t>(pivot * n + c)]);
      }
      std::swap(b[static_cast<std::size_t>(col)], b[static_cast<std::size_t>(pivot)]);
    }

    const double diag = a[static_cast<std::size_t>(col * n + col)];
    for (std::int64_t r = col + 1; r < n; ++r) {
      const double factor = a[static_cast<std::size_t>(r * n + col)] / diag;
      if (!std::isfinite(factor)) return false;
      a[static_cast<std::size_t>(r * n + col)] = 0.0;
      for (std::int64_t c = col + 1; c < n; ++c) {
        a[static_cast<std::size_t>(r * n + c)] -= factor * a[static_cast<std::size_t>(col * n + c)];
      }
      b[static_cast<std::size_t>(r)] -= factor * b[static_cast<std::size_t>(col)];
    }
  }

  for (std::int64_t i = n - 1; i >= 0; --i) {
    double sum = b[static_cast<std::size_t>(i)];
    for (std::int64_t c = i + 1; c < n; ++c) {
      sum -= a[static_cast<std::size_t>(i * n + c)] * b[static_cast<std::size_t>(c)];
    }
    const double diag = a[static_cast<std::size_t>(i * n + i)];
    if (!(std::abs(diag) > 0.0) || !std::isfinite(diag)) return false;
    b[static_cast<std::size_t>(i)] = sum / diag;
    if (!std::isfinite(b[static_cast<std::size_t>(i)])) return false;
  }
  return true;
}

[[nodiscard]] std::vector<double> fit_ridge_coefficients(const DenseMatrix& matrix,
                                                         const std::vector<double>& target,
                                                         std::int64_t skip_feature,
                                                         const std::vector<std::int64_t>& rows,
                                                         double ridge) {
  const std::int64_t p = matrix.feature_count - 1;
  if (p <= 0 || rows.empty()) return {};
  const std::int64_t d = p + 1; // intercept + p features
  std::vector<double> gram(static_cast<std::size_t>(d * d), 0.0);
  std::vector<double> rhs(static_cast<std::size_t>(d), 0.0);

  for (std::int64_t ridx = 0; ridx < static_cast<std::int64_t>(rows.size()); ++ridx) {
    const std::int64_t i = rows[static_cast<std::size_t>(ridx)];
    std::vector<double> xrow(static_cast<std::size_t>(d), 1.0);
    std::int64_t pos = 1;
    for (std::int64_t f = 0; f < matrix.feature_count; ++f) {
      if (f == skip_feature) continue;
      xrow[static_cast<std::size_t>(pos++)] = matrix.values[offset(matrix, i, f)];
    }
    const double y = target[static_cast<std::size_t>(ridx)];
    for (std::int64_t r = 0; r < d; ++r) {
      rhs[static_cast<std::size_t>(r)] += xrow[static_cast<std::size_t>(r)] * y;
      for (std::int64_t c = 0; c < d; ++c) {
        gram[static_cast<std::size_t>(r * d + c)] += xrow[static_cast<std::size_t>(r)] * xrow[static_cast<std::size_t>(c)];
      }
    }
  }
  for (std::int64_t j = 1; j < d; ++j) {
    gram[static_cast<std::size_t>(j * d + j)] += ridge;
  }

  if (!solve_linear_system(gram, rhs, d)) return {};
  return rhs;
}

[[nodiscard]] double predict_ridge_row(const DenseMatrix& matrix,
                                       std::int64_t row,
                                       std::int64_t skip_feature,
                                       const std::vector<double>& coef,
                                       double intercept) {
  if (coef.empty()) return intercept;
  double pred = intercept;
  std::int64_t pos = 0;
  for (std::int64_t f = 0; f < matrix.feature_count; ++f) {
    if (f == skip_feature) continue;
    pred += coef[static_cast<std::size_t>(pos++)] * matrix.values[offset(matrix, row, f)];
  }
  return pred;
}

void collect_combinations_repetition(std::int64_t start,
                                     std::int64_t depth,
                                     std::int64_t feature_count,
                                     std::vector<std::int64_t>& cur,
                                     std::vector<std::vector<std::int64_t>>& out) {
  if (depth == 0) {
    out.push_back(cur);
    return;
  }
  for (std::int64_t i = start; i < feature_count; ++i) {
    cur.push_back(i);
    collect_combinations_repetition(i, depth - 1, feature_count, cur, out);
    cur.pop_back();
  }
}

void collect_combinations_no_repetition(std::int64_t start,
                                        std::int64_t depth,
                                        std::int64_t feature_count,
                                        std::vector<std::int64_t>& cur,
                                        std::vector<std::vector<std::int64_t>>& out) {
  if (depth == 0) {
    out.push_back(cur);
    return;
  }
  for (std::int64_t i = start; i < feature_count; ++i) {
    cur.push_back(i);
    collect_combinations_no_repetition(i + 1, depth - 1, feature_count, cur, out);
    cur.pop_back();
  }
}

[[nodiscard]] Series state_f64(std::vector<double> values) {
  const std::int64_t n = static_cast<std::int64_t>(values.size());
  return pluss::make_series(std::move(values),
                            {n},
                            prep_work_config());
}

[[nodiscard]] Series state_i64(std::vector<std::int64_t> values) {
  const std::int64_t n = static_cast<std::int64_t>(values.size());
  return pluss::make_series(std::move(values),
                            {n},
                            Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU));
}

[[nodiscard]] std::vector<double> vec_f64(const Series& state) {
  if (!state.defined()) return {};
  return state.to(pluss::pCPU, ScalarType::Float64).reshape({state.numel()}).host<double>().array().data;
}

[[nodiscard]] std::vector<std::int64_t> vec_i64(const Series& state) {
  if (!state.defined()) return {};
  return state.to(pluss::pCPU, ScalarType::Int64).reshape({state.numel()}).host<std::int64_t>().array().data;
}

// The distinct values of a column (NaN left out) and how often each occurs, smallest value first. The list of
// categories a model learns is small, so it is the one thing read back.
[[nodiscard]] std::vector<std::pair<std::uint64_t, std::int64_t>> category_counts(const Series& column) {
  const Series seen = seen_in(column);
  const std::int64_t kept = seen.to(ScalarType::Int64).sum().item<std::int64_t>();
  if (kept == 0) return {};
  const Series sorted =
      pluss::series::where(seen, column, pluss::series::full_like(column, std::numeric_limits<double>::infinity()))
          .sort(0, false, false)
          .slice(0, 0, kept);
  const Series values = sorted.unique(true);
  const Series counts = ranked_among(sorted, values, true) - ranked_among(sorted, values, false);
  const ::pluss::detail::ResultRead reading;
  const std::vector<double> distinct = vec_f64(values);
  const std::vector<std::int64_t> repeats = vec_i64(counts);
  std::vector<std::pair<std::uint64_t, std::int64_t>> out{};
  out.reserve(distinct.size());
  for (std::size_t i = 0; i < distinct.size(); ++i) out.emplace_back(key_for_value(distinct[i]), repeats[i]);
  return out;
}

// Where each value sits among the sorted category keys, or -1 when it is not one of them (or is NaN).
[[nodiscard]] Series category_codes(const Series& column, const std::vector<std::uint64_t>& keys) {
  const std::int64_t rows = column.numel();
  const Series flat = column.reshape({rows});
  const Series none = pluss::series::full({rows}, -1.0, ScalarType::Int64, column.platform());
  if (keys.empty()) return none;
  std::vector<double> values{};
  values.reserve(keys.size());
  for (std::uint64_t key : keys) values.push_back(std::bit_cast<double>(key));
  const std::int64_t count = static_cast<std::int64_t>(values.size());
  const Series sorted = pluss::make_series(std::move(values), {count}, prep_work_config()).to(column.platform(), column.scalar_type());
  const Series position = ranked_among(sorted, flat, false);
  const Series safe = position.clamp(0.0, static_cast<double>(count - 1));
  const Series hit = sorted.gather(0, safe).eq(flat).logical_and(position.lt(count));
  return pluss::series::where(hit, safe, none);
}

// A category the encoder has not seen, or a missing value, found anywhere in the codes.
[[nodiscard]] bool any_unseen(const Series& codes) {
  return codes.lt(0.0).to(ScalarType::Int64).sum().item<std::int64_t>() > 0;
}


[[nodiscard]] std::vector<double> flatten_nested(const std::vector<std::vector<double>>& nested) {
  std::vector<double> out{};
  std::size_t total = 0;
  for (const auto& row : nested) total += row.size();
  out.reserve(total);
  for (const auto& row : nested) {
    out.insert(out.end(), row.begin(), row.end());
  }
  return out;
}

[[nodiscard]] std::vector<std::int64_t> nested_sizes(const std::vector<std::vector<double>>& nested) {
  std::vector<std::int64_t> out{};
  out.reserve(nested.size());
  for (const auto& row : nested) out.push_back(static_cast<std::int64_t>(row.size()));
  return out;
}

[[nodiscard]] std::vector<std::vector<double>> unflatten_nested(const std::vector<double>& flat,
                                                                const std::vector<std::int64_t>& sizes) {
  std::vector<std::vector<double>> out{};
  out.reserve(sizes.size());
  std::size_t offset_flat = 0;
  for (std::int64_t n : sizes) {
    const std::size_t count = static_cast<std::size_t>(std::max<std::int64_t>(0, n));
    const std::size_t end = std::min(flat.size(), offset_flat + count);
    out.emplace_back(flat.begin() + static_cast<std::ptrdiff_t>(offset_flat),
                     flat.begin() + static_cast<std::ptrdiff_t>(end));
    offset_flat = end;
  }
  return out;
}

[[nodiscard]] std::vector<std::vector<std::int64_t>> unflatten_nested_i64(const std::vector<std::int64_t>& flat,
                                                                           const std::vector<std::int64_t>& sizes) {
  std::vector<std::vector<std::int64_t>> out{};
  out.reserve(sizes.size());
  std::size_t offset_flat = 0;
  for (std::int64_t n : sizes) {
    const std::size_t count = static_cast<std::size_t>(std::max<std::int64_t>(0, n));
    const std::size_t end = std::min(flat.size(), offset_flat + count);
    out.emplace_back(flat.begin() + static_cast<std::ptrdiff_t>(offset_flat),
                     flat.begin() + static_cast<std::ptrdiff_t>(end));
    offset_flat = end;
  }
  return out;
}

} // namespace

FunctionTransformer::FunctionTransformer(SeriesMapFn map_fn, FunctionTransformerOptions options)
    : options_(options), map_fn_(std::move(map_fn)), learned_(map_fn_ != nullptr) {}

bool FunctionTransformer::trained() const noexcept { return map_fn_ != nullptr; }

Status FunctionTransformer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  if (!map_fn_) {
    return Status::invalid_argument("FunctionTransformer::learn requires a valid callable.");
  }
  if (options_.validate_input) {
    Status check = validate_features(batch);
    if (!check.ok()) return check;
  }
  layout_ = batch.layout;
  feature_count_ = batch.feature_count();
  learned_ = true;
  return Status::success();
}

StatusOr<Series> FunctionTransformer::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  if (!map_fn_) {
    return StatusOr<Series>(Status::invalid_argument("FunctionTransformer::map requires a valid callable."));
  }
  if (options_.validate_input) {
    Status check = validate_features(batch);
    if (!check.ok()) return StatusOr<Series>(std::move(check));
  }

  StatusOr<Series> mapped_or = map_fn_(batch.x);
  if (!mapped_or.ok()) return StatusOr<Series>(mapped_or.status());

  FeatureBatch mapped{
      .x = mapped_or.move_value(),
      .layout = batch.layout,
  };
  Status check = validate_features(mapped);
  if (!check.ok()) {
    return StatusOr<Series>(Status::shape_mismatch("FunctionTransformer::map callable emitted invalid feature shape."));
  }
  if (options_.preserve_sample_count && mapped.sample_count() != batch.sample_count()) {
    return StatusOr<Series>(Status::shape_mismatch("FunctionTransformer::map callable changed sample count."));
  }
  return StatusOr<Series>(std::move(mapped.x));
}

StatusOr<Series> FunctionTransformer::learn_map(const FeatureBatch& batch,
                                                const TrainOptions& learn_options,
                                                const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<std::vector<Series>> FunctionTransformer::dump_state() const {
  return StatusOr<std::vector<Series>>(
      Status::not_implemented("FunctionTransformer::dump_state is unavailable for callable-based stages."));
}

Status FunctionTransformer::load_state(pluss::msharp::RangeView::Series state) {
  (void)state;
  return Status::not_implemented("FunctionTransformer::load_state is unavailable for callable-based stages.");
}

FeatureTransformer::FeatureTransformer(FeatureRemainderPolicy remainder) : remainder_(remainder) {}

bool FeatureTransformer::trained() const noexcept { return trained_; }

Status FeatureTransformer::place(const Placement& where) {
  for (auto& stage : stages_) {
    for (auto& transformer : stage.transformers) {
      Status moved = transformer->place(where);
      if (!moved.ok()) return moved;
    }
  }
  return Status::success();
}

Status FeatureTransformer::add_stage(std::unique_ptr<TransformerBase> transformer,
                                     pluss::msharp::RangeView::Int feature_route) {
  std::vector<std::unique_ptr<TransformerBase>> pipeline{};
  pipeline.push_back(std::move(transformer));
  return add_pipeline(std::move(pipeline), feature_route);
}

Status FeatureTransformer::add_pipeline(std::vector<std::unique_ptr<TransformerBase>> transformers,
                                        pluss::msharp::RangeView::Int feature_route) {
  if (transformers.empty()) {
    return Status::invalid_argument("FeatureTransformer::add_pipeline requires at least one transformer.");
  }
  for (std::size_t i = 0; i < transformers.size(); ++i) {
    if (!transformers[i]) {
      return Status::invalid_argument("FeatureTransformer::add_pipeline contains a null transformer.");
    }
  }
  if (feature_route.empty()) {
    return Status::invalid_argument("FeatureTransformer::add_pipeline requires a non-empty feature_route.");
  }
  std::vector<std::int64_t> route{};
  route.reserve(feature_route.size());
  route.insert(route.end(), feature_route.begin(), feature_route.end());
  stages_.push_back(Stage{
      .transformers = std::move(transformers),
      .feature_route = std::move(route),
  });
  trained_ = false;
  return Status::success();
}

void FeatureTransformer::clear_stages() noexcept {
  stages_.clear();
  trained_ = false;
  feature_count_ = 0;
  output_feature_count_ = 0;
}

std::int64_t FeatureTransformer::stage_count() const noexcept { return static_cast<std::int64_t>(stages_.size()); }

FeatureRemainderPolicy FeatureTransformer::remainder_policy() const noexcept { return remainder_; }

void FeatureTransformer::set_remainder_policy(FeatureRemainderPolicy policy) noexcept {
  remainder_ = policy;
  trained_ = false;
}

Status FeatureTransformer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  const InferOptions infer_options{
      .layout = batch.layout,
      .missing = options.missing,
      .unknown_categorical = options.unknown_categorical,
  };
  StatusOr<Series> mapped_or = learn_map(batch, options, infer_options);
  if (!mapped_or.ok()) return mapped_or.status();
  return Status::success();
}

StatusOr<Series> FeatureTransformer::map(const FeatureBatch& batch, const InferOptions& options) const {
  if (!trained_) {
    return StatusOr<Series>(Status::precondition("FeatureTransformer::map requires learn() before map()."));
  }
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<Series>(std::move(check));
  if (batch.layout != layout_) {
    return StatusOr<Series>(Status::shape_mismatch("FeatureTransformer::map layout mismatch with fitted transformer."));
  }
  if (batch.feature_count() != feature_count_) {
    return StatusOr<Series>(Status::shape_mismatch("FeatureTransformer::map feature count mismatch with fitted transformer."));
  }

  if (stages_.empty()) {
    if (remainder_ == FeatureRemainderPolicy::PassThrough) return StatusOr<Series>(batch.x);
    return StatusOr<Series>(
        Status::invalid_argument("FeatureTransformer::map has no stages and remainder policy is Drop."));
  }

  const std::int64_t expected_samples = batch.sample_count();
  std::vector<Series> outputs{};
  outputs.reserve(stages_.size() + 1);
  std::vector<bool> selected(static_cast<std::size_t>(feature_count_), false);

  for (std::size_t i = 0; i < stages_.size(); ++i) {
    const Stage& stage = stages_[i];
    if (stage.transformers.empty()) {
      return StatusOr<Series>(Status::internal("FeatureTransformer contains an empty stage pipeline."));
    }
    for (std::size_t j = 0; j < stage.transformers.size(); ++j) {
      if (!stage.transformers[j]) {
        return StatusOr<Series>(Status::internal("FeatureTransformer contains a null transformer in stage pipeline."));
      }
    }
    StatusOr<std::vector<std::int64_t>> route_or = normalized_feature_route(
        stage.feature_route, feature_count_, static_cast<std::int64_t>(i), "FeatureTransformer::map");
    if (!route_or.ok()) return StatusOr<Series>(route_or.status());
    const std::vector<std::int64_t> route = route_or.move_value();
    for (std::int64_t idx : route) selected[static_cast<std::size_t>(idx)] = true;

    StatusOr<FeatureBatch> routed_or = select_routed_features(batch, route, static_cast<std::int64_t>(i), "FeatureTransformer::map");
    if (!routed_or.ok()) return StatusOr<Series>(routed_or.status());

    FeatureBatch branch = routed_or.move_value();
    for (std::size_t j = 0; j < stage.transformers.size(); ++j) {
      StatusOr<Series> mapped_or = stage.transformers[j]->map(branch, options);
      if (!mapped_or.ok()) return StatusOr<Series>(mapped_or.status());
      StatusOr<FeatureBatch> mapped_batch_or = mapped_batch_checked(
          mapped_or.move_value(), batch.layout, expected_samples, static_cast<std::int64_t>(i), "FeatureTransformer::map");
      if (!mapped_batch_or.ok()) return StatusOr<Series>(mapped_batch_or.status());
      branch = mapped_batch_or.move_value();
    }
    outputs.push_back(branch.x);
  }

  if (remainder_ == FeatureRemainderPolicy::PassThrough) {
    std::vector<std::int64_t> remainder{};
    remainder.reserve(static_cast<std::size_t>(feature_count_));
    for (std::int64_t f = 0; f < feature_count_; ++f) {
      if (!selected[static_cast<std::size_t>(f)]) remainder.push_back(f);
    }
    if (!remainder.empty()) {
      StatusOr<FeatureBatch> routed_or =
          select_routed_features(batch, remainder, static_cast<std::int64_t>(stages_.size()), "FeatureTransformer::map");
      if (!routed_or.ok()) return StatusOr<Series>(routed_or.status());
      outputs.push_back(routed_or.move_value().x);
    }
  }

  if (outputs.empty()) {
    return StatusOr<Series>(
        Status::invalid_argument("FeatureTransformer::map produced no output features."));
  }
  Series merged = outputs.front();
  const std::int64_t axis = batch.layout == ObservationLayout::Rows ? 1 : 0;
  for (std::size_t i = 1; i < outputs.size(); ++i) {
    merged = merged.unite({outputs[i]}, axis);
  }

  FeatureBatch merged_batch{
      .x = merged,
      .layout = batch.layout,
  };
  check = validate_features(merged_batch);
  if (!check.ok()) {
    return StatusOr<Series>(Status::shape_mismatch("FeatureTransformer::map produced invalid feature shape."));
  }
  if (merged_batch.sample_count() != expected_samples) {
    return StatusOr<Series>(Status::shape_mismatch("FeatureTransformer::map changed sample count."));
  }
  if (output_feature_count_ > 0 && merged_batch.feature_count() != output_feature_count_) {
    return StatusOr<Series>(
        Status::shape_mismatch("FeatureTransformer::map output feature count mismatch with fitted transformer."));
  }
  return StatusOr<Series>(std::move(merged_batch.x));
}

StatusOr<Series> FeatureTransformer::learn_map(const FeatureBatch& batch,
                                              const TrainOptions& learn_options,
                                              const InferOptions& infer_options) {
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<Series>(std::move(check));

  if (stages_.empty()) {
    if (remainder_ == FeatureRemainderPolicy::PassThrough) {
      trained_ = true;
      layout_ = batch.layout;
      feature_count_ = batch.feature_count();
      output_feature_count_ = feature_count_;
      return StatusOr<Series>(batch.x);
    }
    return StatusOr<Series>(
        Status::invalid_argument("FeatureTransformer::learn_map requires at least one stage when remainder policy is Drop."));
  }

  const std::int64_t expected_samples = batch.sample_count();
  std::vector<Series> outputs{};
  outputs.reserve(stages_.size() + 1);
  std::vector<bool> selected(static_cast<std::size_t>(batch.feature_count()), false);

  for (std::size_t i = 0; i < stages_.size(); ++i) {
    Stage& stage = stages_[i];
    if (stage.transformers.empty()) {
      return StatusOr<Series>(Status::internal("FeatureTransformer contains an empty stage pipeline."));
    }
    for (std::size_t j = 0; j < stage.transformers.size(); ++j) {
      if (!stage.transformers[j]) {
        return StatusOr<Series>(Status::internal("FeatureTransformer contains a null transformer in stage pipeline."));
      }
    }
    StatusOr<std::vector<std::int64_t>> route_or = normalized_feature_route(
        stage.feature_route, batch.feature_count(), static_cast<std::int64_t>(i), "FeatureTransformer::learn_map");
    if (!route_or.ok()) return StatusOr<Series>(route_or.status());
    const std::vector<std::int64_t> route = route_or.move_value();
    stage.feature_route = route;
    for (std::int64_t idx : route) selected[static_cast<std::size_t>(idx)] = true;

    StatusOr<FeatureBatch> routed_or =
        select_routed_features(batch, route, static_cast<std::int64_t>(i), "FeatureTransformer::learn_map");
    if (!routed_or.ok()) return StatusOr<Series>(routed_or.status());

    FeatureBatch branch = routed_or.move_value();
    for (std::size_t j = 0; j < stage.transformers.size(); ++j) {
      StatusOr<Series> mapped_or = stage.transformers[j]->learn_map(branch, learn_options, infer_options);
      if (!mapped_or.ok()) return StatusOr<Series>(mapped_or.status());
      StatusOr<FeatureBatch> mapped_batch_or = mapped_batch_checked(
          mapped_or.move_value(), batch.layout, expected_samples, static_cast<std::int64_t>(i), "FeatureTransformer::learn_map");
      if (!mapped_batch_or.ok()) return StatusOr<Series>(mapped_batch_or.status());
      branch = mapped_batch_or.move_value();
    }
    outputs.push_back(branch.x);
  }

  if (remainder_ == FeatureRemainderPolicy::PassThrough) {
    std::vector<std::int64_t> remainder{};
    remainder.reserve(static_cast<std::size_t>(batch.feature_count()));
    for (std::int64_t f = 0; f < batch.feature_count(); ++f) {
      if (!selected[static_cast<std::size_t>(f)]) remainder.push_back(f);
    }
    if (!remainder.empty()) {
      StatusOr<FeatureBatch> routed_or = select_routed_features(
          batch, remainder, static_cast<std::int64_t>(stages_.size()), "FeatureTransformer::learn_map");
      if (!routed_or.ok()) return StatusOr<Series>(routed_or.status());
      outputs.push_back(routed_or.move_value().x);
    }
  }

  if (outputs.empty()) {
    return StatusOr<Series>(
        Status::invalid_argument("FeatureTransformer::learn_map produced no output features."));
  }
  Series merged = outputs.front();
  const std::int64_t axis = batch.layout == ObservationLayout::Rows ? 1 : 0;
  for (std::size_t i = 1; i < outputs.size(); ++i) {
    merged = merged.unite({outputs[i]}, axis);
  }

  FeatureBatch merged_batch{
      .x = merged,
      .layout = batch.layout,
  };
  check = validate_features(merged_batch);
  if (!check.ok()) {
    return StatusOr<Series>(Status::shape_mismatch("FeatureTransformer::learn_map produced invalid feature shape."));
  }
  if (merged_batch.sample_count() != expected_samples) {
    return StatusOr<Series>(Status::shape_mismatch("FeatureTransformer::learn_map changed sample count."));
  }

  trained_ = true;
  layout_ = batch.layout;
  feature_count_ = batch.feature_count();
  output_feature_count_ = merged_batch.feature_count();
  return StatusOr<Series>(std::move(merged_batch.x));
}

StatusOr<std::vector<Series>> FeatureTransformer::dump_state() const {
  std::vector<Series> state{};
  state.reserve(1 + stages_.size() * 3);
  state.push_back(state_f64({
      trained_ ? 1.0 : 0.0,
      static_cast<double>(static_cast<std::int64_t>(layout_)),
      static_cast<double>(feature_count_),
      static_cast<double>(output_feature_count_),
      static_cast<double>(static_cast<std::int64_t>(remainder_)),
      static_cast<double>(stage_count()),
  }));

  for (std::size_t i = 0; i < stages_.size(); ++i) {
    const Stage& stage = stages_[i];
    if (stage.transformers.empty()) {
      return StatusOr<std::vector<Series>>(Status::internal("FeatureTransformer contains an empty stage pipeline."));
    }
    state.push_back(state_i64(stage.feature_route));
    state.push_back(state_i64({static_cast<std::int64_t>(stage.transformers.size())}));
    for (std::size_t j = 0; j < stage.transformers.size(); ++j) {
      if (!stage.transformers[j]) {
        return StatusOr<std::vector<Series>>(Status::internal("FeatureTransformer contains a null transformer in stage pipeline."));
      }
      StatusOr<std::vector<Series>> stage_state_or = stage.transformers[j]->dump_state();
      if (!stage_state_or.ok()) {
        return StatusOr<std::vector<Series>>(
            Status::invalid_argument("FeatureTransformer::dump_state failed at stage "
                                     + std::to_string(i) + " pipeline index " + std::to_string(j)
                                     + ": " + stage_state_or.status().message));
      }
      const std::vector<Series> stage_state = stage_state_or.move_value();
      state.push_back(state_i64({static_cast<std::int64_t>(stage_state.size())}));
      state.insert(state.end(), stage_state.begin(), stage_state.end());
    }
  }
  return StatusOr<std::vector<Series>>(std::move(state));
}

Status FeatureTransformer::load_state(pluss::msharp::RangeView::Series state) {
  if (state.empty()) {
    return Status::invalid_argument("FeatureTransformer::load_state expects at least metadata tensor.");
  }
  const std::vector<double> meta = vec_f64(state.front());
  if (meta.size() < 6) {
    return Status::invalid_argument("FeatureTransformer::load_state invalid metadata.");
  }
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  output_feature_count_ = static_cast<std::int64_t>(meta[3]);
  remainder_ = static_cast<FeatureRemainderPolicy>(static_cast<std::int64_t>(meta[4]));
  const std::int64_t expected_stages = static_cast<std::int64_t>(meta[5]);
  if (expected_stages != static_cast<std::int64_t>(stages_.size())) {
    return Status::invalid_argument(
        "FeatureTransformer::load_state stage count mismatch. Ensure the same stage graph is constructed before load_state().");
  }

  std::size_t cursor = 1;
  for (std::size_t i = 0; i < stages_.size(); ++i) {
    Stage& stage = stages_[i];
    if (stage.transformers.empty()) {
      return Status::internal("FeatureTransformer contains an empty stage pipeline.");
    }
    if (cursor >= state.size()) {
      return Status::invalid_argument("FeatureTransformer::load_state truncated while reading stage route.");
    }
    stage.feature_route = vec_i64(state[cursor++]);
    if (cursor >= state.size()) {
      return Status::invalid_argument("FeatureTransformer::load_state truncated while reading stage pipeline size.");
    }
    const std::vector<std::int64_t> pipeline_meta = vec_i64(state[cursor++]);
    if (pipeline_meta.empty() || pipeline_meta.front() < 0) {
      return Status::invalid_argument("FeatureTransformer::load_state encountered invalid stage pipeline size.");
    }
    const std::size_t pipeline_count = static_cast<std::size_t>(pipeline_meta.front());
    if (pipeline_count != stage.transformers.size()) {
      return Status::invalid_argument("FeatureTransformer::load_state stage pipeline size mismatch.");
    }
    for (std::size_t j = 0; j < pipeline_count; ++j) {
      if (!stage.transformers[j]) {
        return Status::internal("FeatureTransformer contains a null transformer in stage pipeline.");
      }
      if (cursor >= state.size()) {
        return Status::invalid_argument("FeatureTransformer::load_state truncated while reading transformer state size.");
      }
      const std::vector<std::int64_t> count_meta = vec_i64(state[cursor++]);
      if (count_meta.empty() || count_meta.front() < 0) {
        return Status::invalid_argument("FeatureTransformer::load_state encountered invalid transformer state size.");
      }
      const std::size_t state_count = static_cast<std::size_t>(count_meta.front());
      if (cursor + state_count > state.size()) {
        return Status::invalid_argument("FeatureTransformer::load_state truncated while reading transformer state payload.");
      }
      std::vector<Series> payload{};
      payload.reserve(state_count);
      for (std::size_t k = 0; k < state_count; ++k) {
        payload.push_back(state[cursor++]);
      }
      Status s = stage.transformers[j]->load_state(payload);
      if (!s.ok()) {
        return Status::invalid_argument("FeatureTransformer::load_state failed at stage "
                                        + std::to_string(i) + " pipeline index " + std::to_string(j)
                                        + ": " + s.message);
      }
    }
  }
  if (cursor != state.size()) {
    return Status::invalid_argument("FeatureTransformer::load_state contains trailing state tensors.");
  }
  if (!trained_) {
    feature_count_ = 0;
    output_feature_count_ = 0;
  }
  return Status::success();
}

StandardScaler::StandardScaler(StandardScalerOptions options) : options_(options) {}

bool StandardScaler::trained() const noexcept { return trained_; }

Status StandardScaler::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status floor_status = validate_floor(options_.variance_floor, "StandardScaler");
  if (!floor_status.ok()) return floor_status;
  StatusOr<Table> table_or = to_table(batch, "StandardScaler::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  const Series zero = pluss::series::zeros_like(x);
  const Series kept = count.clamp_min(1.0);
  const Series mean = pluss::series::where(seen, x, zero).sum(0, false) / kept;
  const Series deviation = pluss::series::where(seen, x - mean, zero);
  const Series spread = (deviation.square().sum(0, false) / kept).sqrt();
  const Series usable = count.gt(0.0).logical_and(spread.isfinite()).logical_and(spread.gt(options_.variance_floor));
  const Series stddev = pluss::series::where(usable, spread, pluss::series::ones_like(spread));
  center_ = options_.with_centering ? mean : pluss::series::zeros_like(mean);
  scale_ = options_.with_scaling ? stddev : pluss::series::ones_like(stddev);
  trained_ = true;
  return Status::success();
}

StatusOr<Series> StandardScaler::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "StandardScaler::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(center_, batch.x, "StandardScaler::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "StandardScaler::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  const Series usable = scale_.isfinite().logical_and(scale_.abs().gt(options_.variance_floor));
  const Series denominator = pluss::series::where(usable, scale_, pluss::series::ones_like(scale_));
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, (x - center_) / denominator)));
}

StatusOr<Series> StandardScaler::learn_map(const FeatureBatch& batch,
                                           const TrainOptions& learn_options,
                                           const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

MinMaxScaler::MinMaxScaler(MinMaxScalerOptions options) : options_(options) {}

bool MinMaxScaler::trained() const noexcept { return trained_; }

Status MinMaxScaler::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status range_status = validate_range(options_.lower, options_.upper, "MinMaxScaler");
  if (!range_status.ok()) return range_status;
  Status floor_status = validate_floor(options_.range_floor, "MinMaxScaler");
  if (!floor_status.ok()) return floor_status;
  StatusOr<Table> table_or = to_table(batch, "MinMaxScaler::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  const Series infinity = pluss::series::full_like(x, std::numeric_limits<double>::infinity());
  const Series smallest = pluss::series::where(seen, x, infinity).amin(0, false);
  const Series largest = pluss::series::where(seen, x, infinity * -1.0).amax(0, false);
  const Series any = count.gt(0.0);
  data_min_ = pluss::series::where(any, smallest, pluss::series::zeros_like(smallest));
  data_max_ = pluss::series::where(any, largest, pluss::series::ones_like(largest));
  trained_ = true;
  return Status::success();
}

StatusOr<Series> MinMaxScaler::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "MinMaxScaler::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(data_min_, batch.x, "MinMaxScaler::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "MinMaxScaler::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  const double span = options_.upper - options_.lower;
  const Series width = data_max_ - data_min_;
  const Series usable = width.abs().ge(options_.range_floor);
  const Series safe = pluss::series::where(usable, width, pluss::series::ones_like(width));
  Series mapped = pluss::series::where(usable, (x - data_min_) / safe * span + options_.lower,
                                       pluss::series::full_like(x, options_.lower));
  if (options_.clip) mapped = mapped.clamp(options_.lower, options_.upper);
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, mapped)));
}

StatusOr<Series> MinMaxScaler::learn_map(const FeatureBatch& batch,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

RobustScaler::RobustScaler(RobustScalerOptions options) : options_(options) {}

bool RobustScaler::trained() const noexcept { return trained_; }

Status RobustScaler::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status q_status = validate_quantiles(options_.lower_quantile, options_.upper_quantile, "RobustScaler");
  if (!q_status.ok()) return q_status;
  Status floor_status = validate_floor(options_.range_floor, "RobustScaler");
  if (!floor_status.ok()) return floor_status;
  StatusOr<Table> table_or = to_table(batch, "RobustScaler::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  const Series any = count.gt(0.0);
  const Series median = column_quantile(x, seen, count, 0.5);
  const Series low = column_quantile(x, seen, count, options_.lower_quantile);
  const Series high = column_quantile(x, seen, count, options_.upper_quantile);
  const Series range = high - low;
  const Series usable = any.logical_and(range.abs().ge(options_.range_floor));
  center_ = options_.with_centering ? pluss::series::where(any, median, pluss::series::zeros_like(median))
                                    : pluss::series::zeros_like(median);
  scale_ = options_.with_scaling ? pluss::series::where(usable, range, pluss::series::ones_like(range))
                                 : pluss::series::ones_like(range);
  trained_ = true;
  return Status::success();
}

StatusOr<Series> RobustScaler::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "RobustScaler::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(center_, batch.x, "RobustScaler::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "RobustScaler::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, (x - center_) / scale_)));
}

StatusOr<Series> RobustScaler::learn_map(const FeatureBatch& batch,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

SimpleImputer::SimpleImputer(SimpleImputerOptions options) : options_(options) {}

bool SimpleImputer::trained() const noexcept { return trained_; }

Status SimpleImputer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  StatusOr<Table> table_or = to_table(batch, "SimpleImputer::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  const Series any = count.gt(0.0);
  const Series fallback = pluss::series::full_like(count, options_.empty_feature_fallback);
  Series fill = pluss::series::full_like(count, options_.constant_value);
  switch (options_.strategy) {
    case SimpleImputerStrategy::Mean: {
      const Series mean = pluss::series::where(seen, x, pluss::series::zeros_like(x)).sum(0, false) / count.clamp_min(1.0);
      fill = pluss::series::where(any, mean, fallback);
      break;
    }
    case SimpleImputerStrategy::Median:
      fill = pluss::series::where(any, column_quantile(x, seen, count, 0.5), fallback);
      break;
    case SimpleImputerStrategy::MostFrequent: {
      std::vector<Series> modes{};
      for (std::int64_t f = 0; f < table.features; ++f) {
        modes.push_back(column_mode(x.select(1, f), seen.select(1, f), options_.empty_feature_fallback));
      }
      std::vector<Series> rest(modes.begin() + 1, modes.end());
      fill = modes.front().unite(rest, 0);
      break;
    }
    case SimpleImputerStrategy::Constant:
      break;
  }
  fill_values_ = fill;
  trained_ = true;
  return Status::success();
}

StatusOr<Series> SimpleImputer::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "SimpleImputer::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(fill_values_, batch.x, "SimpleImputer::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "SimpleImputer::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, fill_values_.reshape({1, table.features}).expand({table.samples, table.features}), x)));
}

StatusOr<Series> SimpleImputer::learn_map(const FeatureBatch& batch,
                                          const TrainOptions& learn_options,
                                          const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

NeighborImputer::NeighborImputer(NeighborImputerOptions options) : options_(options) {}

bool NeighborImputer::trained() const noexcept { return trained_; }

Status NeighborImputer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status k_status = validate_neighbors(options_.neighbors, "NeighborImputer");
  if (!k_status.ok()) return k_status;
  Status floor_status = validate_floor(options_.distance_floor, "NeighborImputer");
  if (!floor_status.ok()) return floor_status;

  StatusOr<Table> table_or = to_table(batch, "NeighborImputer::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  train_values_ = x;
  const Series mean = pluss::series::where(seen, x, pluss::series::zeros_like(x)).sum(0, false) / count.clamp_min(1.0);
  fallback_ = pluss::series::where(count.gt(0.0), mean, pluss::series::full_like(count, options_.empty_feature_fallback));
  trained_ = true;
  return Status::success();
}

StatusOr<Series> NeighborImputer::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "NeighborImputer::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(fallback_, batch.x, "NeighborImputer::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "NeighborImputer::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const std::int64_t features = table.features;
  const std::int64_t known = train_values_.size(0);
  const std::int64_t reach = std::min<std::int64_t>(options_.neighbors, known);

  const Series missing = table.x.isnan();
  const Series train_seen = seen_in(train_values_).to(table.x.scalar_type());
  const Series train_zero = pluss::series::where(train_seen.gt(0.0), train_values_, pluss::series::zeros_like(train_values_));
  const Series identity = pluss::series::eye(features, features, config_like(table.x));
  const Series infinity = pluss::series::full_like(train_zero.select(1, 0), std::numeric_limits<double>::infinity());
  const Series position = pluss::series::arange(0, reach, config_like(table.x)).reshape({1, reach});

  // Features are filled in order, and a filled one counts as known for the ones after it.
  Series matrix = table.x;
  for (std::int64_t f = 0; f < features; ++f) {
    const Series keep = identity.select(0, f) * -1.0 + 1.0;
    const Series known_now = matrix.isnan().logical_not().to(matrix.scalar_type());
    const Series query = pluss::series::where(known_now.gt(0.0), matrix, pluss::series::zeros_like(matrix)) * keep;
    const Series query_known = known_now * keep;
    const Series train_known = train_seen * keep;
    const Series train_values = train_zero * keep;
    const Series distance = (query.square().matmul(train_known.transpose(0, 1)) -
                             query.matmul(train_values.transpose(0, 1)) * 2.0 +
                             query_known.matmul(train_values.square().transpose(0, 1))).clamp_min(0.0);
    const Series overlap = query_known.matmul(train_known.transpose(0, 1));
    const Series target = train_values_.select(1, f);
    const Series candidate = train_seen.select(1, f).reshape({1, known}).gt(0.0).logical_and(overlap.gt(0.0));
    const Series ranked = pluss::series::where(candidate, distance, infinity.reshape({1, known}).expand({table.samples, known}));
    const Series order = ranked.argsort(1, false, true).slice(1, 0, reach);
    const Series nearest = ranked.gather(1, order);
    const Series values = pluss::series::where(train_seen.select(1, f).gt(0.0), target, pluss::series::zeros_like(target))
                              .reshape({1, known}).expand({table.samples, known}).gather(1, order);
    const Series found = candidate.to(matrix.scalar_type()).sum(1, true);
    const Series chosen = position.lt(found.clamp(0.0, static_cast<double>(reach)));
    Series weight;
    if (options_.weighting == NeighborImputerWeighting::Uniform) {
      weight = chosen.to(matrix.scalar_type());
    } else {
      const Series exact = chosen.logical_and(nearest.le(options_.distance_floor));
      const Series any_exact = exact.to(matrix.scalar_type()).sum(1, true).gt(0.0);
      const Series inverse = chosen.to(matrix.scalar_type()) / (pluss::series::where(chosen, nearest, pluss::series::zeros_like(nearest)) + options_.distance_floor).sqrt();
      weight = pluss::series::where(any_exact, exact.to(matrix.scalar_type()), inverse);
    }
    const Series numerator = (weight * values).sum(1, false);
    const Series denominator = weight.sum(1, false);
    const Series fallback = fallback_.select(0, f);
    const Series filled = pluss::series::where(denominator.gt(0.0), numerator / denominator.clamp_min(std::numeric_limits<double>::min()),
                                               fallback.expand({table.samples}));
    const Series column = pluss::series::where(missing.select(1, f), filled, matrix.select(1, f));
    const Series column_mask = identity.select(0, f).reshape({1, features}).gt(0.0);
    matrix = pluss::series::where(column_mask, column.reshape({table.samples, 1}).expand({table.samples, features}), matrix);
  }
  return StatusOr<Series>(from_table(table, matrix));
}

StatusOr<Series> NeighborImputer::learn_map(const FeatureBatch& batch,
                                            const TrainOptions& learn_options,
                                            const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

IterativeImputer::IterativeImputer(IterativeImputerOptions options) : options_(options) {}

bool IterativeImputer::trained() const noexcept { return trained_; }

Status IterativeImputer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status rounds_status = validate_rounds(options_.rounds, "IterativeImputer");
  if (!rounds_status.ok()) return rounds_status;
  if (!std::isfinite(options_.ridge) || options_.ridge < 0.0) {
    return Status::invalid_argument("IterativeImputer requires finite ridge >= 0.");
  }

  StatusOr<Table> table_or = to_table(batch, "IterativeImputer::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  const std::int64_t features = table.features;

  const Series mean = pluss::series::where(seen, x, pluss::series::zeros_like(x)).sum(0, false) / count.clamp_min(1.0);
  fallback_ = pluss::series::where(count.gt(0.0), mean, pluss::series::full_like(count, options_.empty_feature_fallback));
  const Series missing = x.isnan();
  Series matrix = pluss::series::where(missing, fallback_.reshape({1, features}).expand({table.samples, features}), x);

  coefs_ = pluss::series::zeros({features, features}, config_like(x));
  intercept_ = pluss::series::zeros({features}, config_like(x));
  solved_ = pluss::series::zeros({features}, config_like(x));
  if (features <= 1) {
    trained_ = true;
    return Status::success();
  }

  const Series identity = pluss::series::eye(features, features, config_like(x));
  const Series ones_column = pluss::series::ones({table.samples, 1}, config_like(x));
  const Series bias_identity = pluss::series::eye(features + 1, features + 1, config_like(x));
  for (std::int64_t round = 0; round < options_.rounds; ++round) {
    for (std::int64_t f = 0; f < features; ++f) {
      const Series observed = missing.select(1, f).logical_not().to(x.scalar_type());
      if (observed.sum().item<double>() == 0.0) continue;
      const Series own = identity.select(0, f);
      const Series design = ones_column.unite(std::vector<Series>{matrix * (own * -1.0 + 1.0).reshape({1, features})}, 1);
      const Series weighted = design * observed.reshape({table.samples, 1});
      Series gram = weighted.transpose(0, 1).matmul(design);
      const Series rhs = weighted.transpose(0, 1).matmul(matrix.select(1, f).reshape({table.samples, 1}));
      const Series pad = pluss::series::zeros({1}, config_like(x)).unite(std::vector<Series>{(own * -1.0 + 1.0) * options_.ridge + own}, 0);
      gram = gram + bias_identity * pad.reshape({1, features + 1});
      Series beta;
      try {
        const Series chol = for_solver(gram).linearalg.cholesky();
        beta = chol.linearalg.cholesky_solve(for_solver(rhs)).reshape({features + 1}).to(x.scalar_type());
      } catch (const std::exception&) {
        continue;
      }
      if (!all_finite(beta)) continue;
      const Series row = own.reshape({features, 1}).gt(0.0);
      const Series place_row = row.expand({features, features});
      coefs_ = pluss::series::where(place_row, beta.slice(0, 1, features + 1).reshape({1, features}).expand({features, features}), coefs_);
      intercept_ = pluss::series::where(own.gt(0.0), beta.select(0, 0), intercept_);
      solved_ = pluss::series::where(own.gt(0.0), pluss::series::ones_like(solved_), solved_);
      matrix = refill_feature(matrix, missing, coefs_, intercept_, solved_, f);
    }
  }
  trained_ = true;
  return Status::success();
}

StatusOr<Series> IterativeImputer::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "IterativeImputer::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(fallback_, batch.x, "IterativeImputer::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "IterativeImputer::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series missing = x.isnan();
  Series matrix = pluss::series::where(missing, fallback_.reshape({1, table.features}).expand({table.samples, table.features}), x);
  if (feature_count_ > 1) {
    for (std::int64_t round = 0; round < options_.rounds; ++round) {
      for (std::int64_t f = 0; f < table.features; ++f) {
        matrix = refill_feature(matrix, missing, coefs_, intercept_, solved_, f);
      }
    }
  }
  return StatusOr<Series>(from_table(table, matrix));
}

StatusOr<Series> IterativeImputer::learn_map(const FeatureBatch& batch,
                                             const TrainOptions& learn_options,
                                             const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

VectorNormalizer::VectorNormalizer(VectorNormalizerOptions options) : options_(options) {}

bool VectorNormalizer::trained() const noexcept { return trained_; }

Status VectorNormalizer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status floor_status = validate_floor(options_.floor, "VectorNormalizer");
  if (!floor_status.ok()) return floor_status;
  StatusOr<Table> table_or = to_table(batch, "VectorNormalizer::learn");
  if (!table_or.ok()) return table_or.status();
  layout_ = table_or.value().layout;
  feature_count_ = table_or.value().features;
  trained_ = true;
  return Status::success();
}

StatusOr<Series> VectorNormalizer::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "VectorNormalizer::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "VectorNormalizer::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  const Series kept = pluss::series::where(isnan, pluss::series::zeros_like(x), x);
  Series norm;
  if (options_.norm == VectorNorm::L1) {
    norm = kept.abs().sum(1, true);
  } else if (options_.norm == VectorNorm::L2) {
    norm = kept.square().sum(1, true).sqrt();
  } else {
    norm = kept.abs().amax(1, true);
  }
  norm = pluss::series::where(norm.ge(options_.floor), norm, pluss::series::ones_like(norm));
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, x / norm)));
}

StatusOr<Series> VectorNormalizer::learn_map(const FeatureBatch& batch,
                                             const TrainOptions& learn_options,
                                             const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

MaxAbsScaler::MaxAbsScaler(MaxAbsScalerOptions options) : options_(options) {}

bool MaxAbsScaler::trained() const noexcept { return trained_; }

Status MaxAbsScaler::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status floor_status = validate_floor(options_.floor, "MaxAbsScaler");
  if (!floor_status.ok()) return floor_status;
  StatusOr<Table> table_or = to_table(batch, "MaxAbsScaler::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  layout_ = table.layout;
  feature_count_ = table.features;
  const Series largest = pluss::series::where(seen, x.abs(), pluss::series::zeros_like(x)).amax(0, false);
  scale_ = pluss::series::where(largest.ge(options_.floor), largest, pluss::series::ones_like(largest));
  trained_ = true;
  return Status::success();
}

StatusOr<Series> MaxAbsScaler::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "MaxAbsScaler::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(scale_, batch.x, "MaxAbsScaler::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "MaxAbsScaler::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, x / scale_)));
}

StatusOr<Series> MaxAbsScaler::learn_map(const FeatureBatch& batch,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

QuantileMap::QuantileMap(QuantileMapOptions options) : options_(options) {}

bool QuantileMap::trained() const noexcept { return trained_; }

Status QuantileMap::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status clip_status = validate_unit_interval(options_.clip, "QuantileMap");
  if (!clip_status.ok()) return clip_status;
  if (!(options_.clip < 0.5)) {
    return Status::invalid_argument("QuantileMap requires clip < 0.5.");
  }
  StatusOr<Table> table_or = to_table(batch, "QuantileMap::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  layout_ = table.layout;
  feature_count_ = table.features;
  counts_ = seen.to(x.scalar_type()).sum(0, false);
  sorted_ = pluss::series::where(seen, x, pluss::series::full_like(x, std::numeric_limits<double>::infinity())).sort(0, false, false);
  trained_ = true;
  return Status::success();
}

StatusOr<Series> QuantileMap::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "QuantileMap::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(sorted_, batch.x, "QuantileMap::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "QuantileMap::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  std::vector<Series> columns{};
  for (std::int64_t f = 0; f < table.features; ++f) {
    const Series column = x.select(1, f);
    const Series count = counts_.select(0, f);
    const Series below = ranked_among(sorted_.select(1, f), column, false).to(x.scalar_type());
    const Series upto = ranked_among(sorted_.select(1, f), column, true).to(x.scalar_type()).minimum(count);
    const Series size = count.clamp_min(1.0);
    const Series rank = (below + upto) * 0.5 / size;
    Series p = rank.clamp(0.0, 1.0);
    p = pluss::series::where(count.eq(1.0), pluss::series::full_like(p, 0.5), p);
    p = p.clamp(options_.clip, 1.0 - options_.clip);
    Series out = options_.output == QuantileMapOutput::Uniform ? p : normal_quantile_of(p);
    out = pluss::series::where(count.eq(0.0), pluss::series::full_like(out, std::numeric_limits<double>::quiet_NaN()), out);
    columns.push_back(pluss::series::where(column.isnan(), column, out).reshape({table.samples, 1}));
  }
  std::vector<Series> rest(columns.begin() + 1, columns.end());
  return StatusOr<Series>(from_table(table, columns.front().unite(rest, 1)));
}

StatusOr<Series> QuantileMap::learn_map(const FeatureBatch& batch,
                                        const TrainOptions& learn_options,
                                        const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

PowerMap::PowerMap(PowerMapOptions options) : options_(options) {}

bool PowerMap::trained() const noexcept { return trained_; }

Status PowerMap::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status floor_status = validate_floor(options_.variance_floor, "PowerMap");
  if (!floor_status.ok()) return floor_status;
  Status grid_status = validate_grid(options_.lambda_grid, "PowerMap");
  if (!grid_status.ok()) return grid_status;
  if (!(options_.lambda_max > options_.lambda_min) || !std::isfinite(options_.lambda_min) || !std::isfinite(options_.lambda_max)) {
    return Status::invalid_argument("PowerMap requires finite lambda_min < lambda_max.");
  }
  if (options_.lambda.has_value() && !std::isfinite(*options_.lambda)) {
    return Status::invalid_argument("PowerMap requires finite lambda when explicitly provided.");
  }

  StatusOr<Table> table_or = to_table(batch, "PowerMap::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series seen = seen_in(x);
  const Series count = seen.to(x.scalar_type()).sum(0, false);
  const Series any = count.gt(0.0);
  const Series zero = pluss::series::zeros_like(x);
  const bool box_cox = options_.mode == PowerMapMode::BoxCox;
  if (box_cox) {
    const Series bad = seen.logical_and(x.gt(0.0).logical_not());
    if (bad.to(ScalarType::Int64).sum().item<std::int64_t>() > 0) {
      return Status::invalid_argument("PowerMap(BoxCox) requires strictly positive observed values.");
    }
  }
  layout_ = table.layout;
  feature_count_ = table.features;
  const auto transform = [&](const Series& lambda) {
    return box_cox ? box_cox_of(x, lambda) : yeo_johnson_of(x, lambda);
  };
  const Series kept = count.clamp_min(1.0);
  const Series ones = pluss::series::ones_like(count);

  Series best_lambda = ones;
  if (options_.lambda.has_value()) {
    best_lambda = ones * *options_.lambda;
  } else {
    const double step = (options_.lambda_max - options_.lambda_min) / static_cast<double>(options_.lambda_grid - 1);
    const Series safe_x = pluss::series::where(seen, x, pluss::series::ones_like(x));
    Series log_term;
    if (box_cox) {
      log_term = safe_x.log();
    } else {
      const Series negative = x.lt(0.0);
      log_term = pluss::series::where(negative, (safe_x * -1.0).log1p() * -1.0, safe_x.log1p());
    }
    const Series log_sum = pluss::series::where(seen, log_term, zero).sum(0, false);
    Series best_score = pluss::series::full_like(count, -std::numeric_limits<double>::infinity());
    for (std::int64_t gi = 0; gi < options_.lambda_grid; ++gi) {
      const double l = options_.lambda_min + step * static_cast<double>(gi);
      const Series moved = pluss::series::where(seen, transform(ones * l), zero);
      const Series mean = moved.sum(0, false) / kept;
      const Series spread = pluss::series::where(seen, moved - mean, zero);
      const Series var = spread.square().sum(0, false) / kept;
      const Series valid = var.gt(0.0).logical_and(var.isfinite()).logical_and(any);
      const Series score = count * var.clamp_min(std::numeric_limits<double>::min()).log() * -0.5 + log_sum * (l - 1.0);
      const Series better = valid.logical_and(score.gt(best_score));
      best_lambda = pluss::series::where(better, ones * l, best_lambda);
      best_score = pluss::series::where(better, score, best_score);
    }

    // The grid only locates the exponent to within one step: a golden-section search over the two grid cells around
    // each column's best point settles it to the continuous maximum of the same likelihood.
    const Series found = best_score.gt(-std::numeric_limits<double>::infinity());
    const auto likelihood = [&](const Series& l) {
      const Series moved = pluss::series::where(seen, transform(l), zero);
      const Series mean = moved.sum(0, false) / kept;
      const Series spread = pluss::series::where(seen, moved - mean, zero);
      const Series var = spread.square().sum(0, false) / kept;
      const Series valid = var.gt(0.0).logical_and(var.isfinite()).logical_and(any);
      const Series value = count * var.clamp_min(std::numeric_limits<double>::min()).log() * -0.5 + log_sum * l.add(-1.0);
      return pluss::series::where(valid, value, pluss::series::full_like(value, -std::numeric_limits<double>::infinity()));
    };
    constexpr std::int64_t refine_steps = 40;
    const double golden = 0.5 * (std::sqrt(5.0) - 1.0);
    Series lo = (best_lambda - step).clamp_min(options_.lambda_min);
    Series hi = (best_lambda + step).clamp(options_.lambda_min, options_.lambda_max);
    for (std::int64_t it = 0; it < refine_steps; ++it) {
      const Series width = hi - lo;
      const Series c = hi - width * golden;
      const Series d = lo + width * golden;
      const Series left = likelihood(c).gt(likelihood(d));
      hi = pluss::series::where(left, d, hi);
      lo = pluss::series::where(left, lo, c);
    }
    const Series refined = (lo + hi) * 0.5;
    const Series improves = found.logical_and(likelihood(refined).ge(best_score));
    best_lambda = pluss::series::where(improves, refined, best_lambda);
  }
  best_lambda = pluss::series::where(any, best_lambda, ones);

  Series center = pluss::series::zeros_like(count);
  Series scale = ones;
  if (options_.standardize) {
    const Series moved = pluss::series::where(seen, transform(best_lambda), zero);
    const Series mean = moved.sum(0, false) / kept;
    const Series spread = pluss::series::where(seen, moved - mean, zero);
    const Series stddev = (spread.square().sum(0, false) / kept).sqrt();
    center = pluss::series::where(any, mean, center);
    scale = pluss::series::where(any.logical_and(stddev.ge(options_.variance_floor)), stddev, ones);
  }
  lambda_ = best_lambda;
  center_ = center;
  scale_ = scale;
  trained_ = true;
  return Status::success();
}

StatusOr<Series> PowerMap::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "PowerMap::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  const std::string apart = ::pluss::ai::detail::model_mismatch(lambda_, batch.x, "PowerMap::map");
  if (!apart.empty()) return StatusOr<Series>(Status::invalid_argument(apart));
  StatusOr<Table> table_or = to_table(batch, "PowerMap::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  const bool box_cox = options_.mode == PowerMapMode::BoxCox;
  if (box_cox) {
    const Series bad = isnan.logical_not().logical_and(x.gt(0.0).logical_not());
    if (bad.to(ScalarType::Int64).sum().item<std::int64_t>() > 0) {
      return StatusOr<Series>(Status::invalid_argument("PowerMap(BoxCox) map() saw non-positive values."));
    }
  }
  Series moved = box_cox ? box_cox_of(x, lambda_) : yeo_johnson_of(x, lambda_);
  if (options_.standardize) moved = (moved - center_) / scale_;
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, moved)));
}

StatusOr<Series> PowerMap::learn_map(const FeatureBatch& batch,
                                     const TrainOptions& learn_options,
                                     const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

ThresholdBinarizer::ThresholdBinarizer(ThresholdBinarizerOptions options) : options_(options) {}

bool ThresholdBinarizer::trained() const noexcept { return trained_; }

Status ThresholdBinarizer::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  if (!std::isfinite(options_.threshold) || !std::isfinite(options_.low_value) || !std::isfinite(options_.high_value)) {
    return Status::invalid_argument("ThresholdBinarizer requires finite threshold/low/high values.");
  }
  StatusOr<Table> table_or = to_table(batch, "ThresholdBinarizer::learn");
  if (!table_or.ok()) return table_or.status();
  layout_ = table_or.value().layout;
  feature_count_ = table_or.value().features;
  trained_ = true;
  return Status::success();
}

StatusOr<Series> ThresholdBinarizer::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "ThresholdBinarizer::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "ThresholdBinarizer::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;
  const Series isnan = x.isnan();
  const Series high = x.gt(options_.threshold).to(x.scalar_type());
  const Series binary = high * (options_.high_value - options_.low_value) + options_.low_value;
  return StatusOr<Series>(from_table(table, pluss::series::where(isnan, x, binary)));
}

StatusOr<Series> ThresholdBinarizer::learn_map(const FeatureBatch& batch,
                                               const TrainOptions& learn_options,
                                               const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

PolynomialLift::PolynomialLift(PolynomialLiftOptions options) : options_(options) {}

bool PolynomialLift::trained() const noexcept { return trained_; }

Status PolynomialLift::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  if (options_.degree < 1) {
    return Status::invalid_argument("PolynomialLift requires degree >= 1.");
  }
  StatusOr<Table> table_or = to_table(batch, "PolynomialLift::learn");
  if (!table_or.ok()) return table_or.status();
  layout_ = table_or.value().layout;
  feature_count_ = table_or.value().features;
  terms_.clear();
  out_feature_count_ = options_.include_bias ? 1 : 0;

  std::vector<std::int64_t> cur{};
  for (std::int64_t d = 1; d <= options_.degree; ++d) {
    if (options_.interactions_only) {
      collect_combinations_no_repetition(0, d, feature_count_, cur, terms_);
    } else {
      collect_combinations_repetition(0, d, feature_count_, cur, terms_);
    }
  }
  out_feature_count_ += static_cast<std::int64_t>(terms_.size());
  trained_ = true;
  return Status::success();
}

StatusOr<Series> PolynomialLift::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "PolynomialLift::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "PolynomialLift::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const Series& x = table.x;

  // A term holding a NaN is NaN, which multiplying already gives.
  std::vector<Series> columns{};
  if (options_.include_bias) columns.push_back(pluss::series::ones_like(x.select(1, 0)));
  for (const auto& term : terms_) {
    Series product = x.select(1, term.front());
    for (std::size_t i = 1; i < term.size(); ++i) product = product * x.select(1, term[i]);
    columns.push_back(product);
  }
  std::vector<Series> rest(columns.begin() + 1, columns.end());
  const Series lifted = columns.front().reshape({table.samples, 1}).unite(
      [&] { std::vector<Series> shaped{}; for (const Series& c : rest) shaped.push_back(c.reshape({table.samples, 1})); return shaped; }(), 1);
  return StatusOr<Series>(from_table(table, lifted));
}

StatusOr<Series> PolynomialLift::learn_map(const FeatureBatch& batch,
                                           const TrainOptions& learn_options,
                                           const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

OneHotEncoder::OneHotEncoder(OneHotEncoderOptions options) : options_(options) {}

bool OneHotEncoder::trained() const noexcept { return trained_; }

Status OneHotEncoder::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status max_cat_status = validate_max_categories(options_.max_categories, "OneHotEncoder");
  if (!max_cat_status.ok()) return max_cat_status;
  StatusOr<Table> table_or = to_table(batch, "OneHotEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  layout_ = table.layout;
  feature_count_ = table.features;
  category_keys_.assign(static_cast<std::size_t>(feature_count_), {});
  feature_offsets_.assign(static_cast<std::size_t>(feature_count_), 0);
  feature_widths_.assign(static_cast<std::size_t>(feature_count_), 0);
  encoded_feature_count_ = 0;
  for (std::int64_t f = 0; f < feature_count_; ++f) {
    std::vector<std::pair<std::uint64_t, std::int64_t>> ranked = category_counts(table.x.select(1, f));
    const std::size_t cap = options_.max_categories > 0 ? static_cast<std::size_t>(options_.max_categories) : ranked.size();
    bool active = true;
    if (ranked.size() > cap) {
      switch (options_.overflow) {
        case CategoryOverflowPolicy::Error: {
          return Status::invalid_argument("OneHotEncoder observed feature cardinality above max_categories.");
        }
        case CategoryOverflowPolicy::SkipFeature: {
          active = false;
          ranked.clear();
          break;
        }
        case CategoryOverflowPolicy::KeepMostFrequent: {
          std::stable_sort(ranked.begin(),
                           ranked.end(),
                           [](const auto& lhs, const auto& rhs) {
                             if (lhs.second != rhs.second) return lhs.second > rhs.second;
                             return std::bit_cast<double>(lhs.first) < std::bit_cast<double>(rhs.first);
                           });
          ranked.resize(cap);
          break;
        }
      }
    }
    std::vector<std::uint64_t> keys{};
    keys.reserve(ranked.size());
    for (const auto& [key, _count] : ranked) keys.push_back(key);
    std::sort(keys.begin(), keys.end(), [](std::uint64_t a, std::uint64_t b) {
      return std::bit_cast<double>(a) < std::bit_cast<double>(b);
    });
    if (!active) keys.clear();
    category_keys_[static_cast<std::size_t>(f)] = std::move(keys);
    std::int64_t width = static_cast<std::int64_t>(category_keys_[static_cast<std::size_t>(f)].size());
    if (active && options_.include_unknown_bucket) ++width;
    feature_offsets_[static_cast<std::size_t>(f)] = encoded_feature_count_;
    feature_widths_[static_cast<std::size_t>(f)] = width;
    encoded_feature_count_ += width;
  }
  if (encoded_feature_count_ <= 0) {
    return Status::invalid_argument("OneHotEncoder produced zero output features; adjust category options.");
  }
  trained_ = true;
  return Status::success();
}

Status OneHotEncoder::learn(const pluss::table::Shelf& feature, const TrainOptions& options) {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "OneHotEncoder::learn(Shelf)");
  if (!batch_or.ok()) return batch_or.status();
  return learn(batch_or.value(), options);
}

StatusOr<Series> OneHotEncoder::map(const FeatureBatch& batch, const InferOptions& options) const {
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "OneHotEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "OneHotEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const ScalarType type = table.x.scalar_type();

  std::vector<Series> blocks{};
  for (std::int64_t f = 0; f < table.features; ++f) {
    const auto& keys = category_keys_[static_cast<std::size_t>(f)];
    const std::int64_t width = feature_widths_[static_cast<std::size_t>(f)];
    if (width <= 0) continue;
    const Series codes = category_codes(table.x.select(1, f), keys);
    if (any_unseen(codes) && options.unknown_categorical == UnknownCategoryPolicy::Error) {
      return StatusOr<Series>(Status::invalid_argument("OneHotEncoder saw unknown category during map()."));
    }
    // An unseen category goes to the extra bucket when there is one and the policy asks for it, otherwise nowhere.
    const std::int64_t bucket = (options_.include_unknown_bucket && options.unknown_categorical == UnknownCategoryPolicy::MissingBucket)
                                    ? static_cast<std::int64_t>(keys.size())
                                    : -1;
    const Series slot = pluss::series::where(codes.lt(0.0), pluss::series::full_like(codes, static_cast<double>(bucket)), codes);
    const Series positions = pluss::series::arange(0, width, config_like(table.x)).reshape({1, width});
    blocks.push_back(positions.eq(slot.to(type).reshape({table.samples, 1})).to(type));
  }
  std::vector<Series> rest(blocks.begin() + 1, blocks.end());
  return StatusOr<Series>(from_table(table, blocks.front().unite(rest, 1)));
}

StatusOr<Series> OneHotEncoder::map(const pluss::table::Shelf& feature, const InferOptions& options) const {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "OneHotEncoder::map(Shelf)");
  if (!batch_or.ok()) return StatusOr<Series>(batch_or.status());
  return map(batch_or.value(), options);
}

StatusOr<Series> OneHotEncoder::learn_map(const FeatureBatch& batch,
                                          const TrainOptions& learn_options,
                                          const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<Series> OneHotEncoder::learn_map(const pluss::table::Shelf& feature,
                                          const TrainOptions& learn_options,
                                          const InferOptions& infer_options) {
  Status s = learn(feature, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(feature, infer_options);
}

FrequencyEncoder::FrequencyEncoder(FrequencyEncoderOptions options) : options_(options) {}

bool FrequencyEncoder::trained() const noexcept { return trained_; }

Status FrequencyEncoder::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status max_cat_status = validate_max_categories(options_.max_categories, "FrequencyEncoder");
  if (!max_cat_status.ok()) return max_cat_status;
  Status unknown_status = validate_unit_interval(options_.unknown_frequency, "FrequencyEncoder");
  if (!unknown_status.ok()) return unknown_status;
  StatusOr<Table> table_or = to_table(batch, "FrequencyEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  layout_ = table.layout;
  feature_count_ = table.features;
  category_keys_.assign(static_cast<std::size_t>(feature_count_), {});
  category_freqs_.assign(static_cast<std::size_t>(feature_count_), {});
  for (std::int64_t f = 0; f < feature_count_; ++f) {
    std::vector<std::pair<std::uint64_t, std::int64_t>> ranked = category_counts(table.x.select(1, f));
    const std::size_t cap = options_.max_categories > 0 ? static_cast<std::size_t>(options_.max_categories) : ranked.size();
    if (ranked.size() > cap) {
      switch (options_.overflow) {
        case CategoryOverflowPolicy::Error: {
          return Status::invalid_argument("FrequencyEncoder observed feature cardinality above max_categories.");
        }
        case CategoryOverflowPolicy::SkipFeature: {
          ranked.clear();
          break;
        }
        case CategoryOverflowPolicy::KeepMostFrequent: {
          std::stable_sort(ranked.begin(),
                           ranked.end(),
                           [](const auto& lhs, const auto& rhs) {
                             if (lhs.second != rhs.second) return lhs.second > rhs.second;
                             return std::bit_cast<double>(lhs.first) < std::bit_cast<double>(rhs.first);
                           });
          ranked.resize(cap);
          break;
        }
      }
    }
    const double total = static_cast<double>(std::accumulate(
        ranked.begin(),
        ranked.end(),
        std::int64_t{0},
        [](std::int64_t acc, const std::pair<std::uint64_t, std::int64_t>& item) { return acc + item.second; }));
    std::sort(ranked.begin(), ranked.end(), [](const auto& lhs, const auto& rhs) {
      return std::bit_cast<double>(lhs.first) < std::bit_cast<double>(rhs.first);
    });
    auto& keys = category_keys_[static_cast<std::size_t>(f)];
    auto& freqs = category_freqs_[static_cast<std::size_t>(f)];
    keys.reserve(ranked.size());
    freqs.reserve(ranked.size());
    for (const auto& [key, count] : ranked) {
      keys.push_back(key);
      freqs.push_back(total > 0.0 ? static_cast<double>(count) / total : 0.0);
    }
  }
  trained_ = true;
  return Status::success();
}

Status FrequencyEncoder::learn(const pluss::table::Shelf& feature, const TrainOptions& options) {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "FrequencyEncoder::learn(Shelf)");
  if (!batch_or.ok()) return batch_or.status();
  return learn(batch_or.value(), options);
}

StatusOr<Series> FrequencyEncoder::map(const FeatureBatch& batch, const InferOptions& options) const {
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "FrequencyEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "FrequencyEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const ScalarType type = table.x.scalar_type();

  std::vector<Series> columns{};
  for (std::int64_t f = 0; f < table.features; ++f) {
    const auto& keys = category_keys_[static_cast<std::size_t>(f)];
    const auto& freqs = category_freqs_[static_cast<std::size_t>(f)];
    const Series codes = category_codes(table.x.select(1, f), keys);
    double unseen = 0.0;
    if (any_unseen(codes)) {
      switch (options.unknown_categorical) {
        case UnknownCategoryPolicy::Error:
          return StatusOr<Series>(Status::invalid_argument("FrequencyEncoder saw unknown category during map()."));
        case UnknownCategoryPolicy::MissingBucket:
          unseen = options_.unknown_frequency;
          break;
        case UnknownCategoryPolicy::Ignore:
          break;
      }
    }
    std::vector<double> table_values{unseen};
    table_values.insert(table_values.end(), freqs.begin(), freqs.end());
    const std::int64_t size = static_cast<std::int64_t>(table_values.size());
    const Series lookup = pluss::make_series(std::move(table_values), {size}, prep_work_config()).to(table.x.platform(), type);
    columns.push_back(lookup.gather(0, (codes + 1).reshape({table.samples})).reshape({table.samples, 1}));
  }
  std::vector<Series> rest(columns.begin() + 1, columns.end());
  return StatusOr<Series>(from_table(table, columns.front().unite(rest, 1)));
}

StatusOr<Series> FrequencyEncoder::map(const pluss::table::Shelf& feature, const InferOptions& options) const {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "FrequencyEncoder::map(Shelf)");
  if (!batch_or.ok()) return StatusOr<Series>(batch_or.status());
  return map(batch_or.value(), options);
}

StatusOr<Series> FrequencyEncoder::learn_map(const FeatureBatch& batch,
                                             const TrainOptions& learn_options,
                                             const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<Series> FrequencyEncoder::learn_map(const pluss::table::Shelf& feature,
                                             const TrainOptions& learn_options,
                                             const InferOptions& infer_options) {
  Status s = learn(feature, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(feature, infer_options);
}

namespace {

template <class EncoderOptions>
[[nodiscard]] std::vector<std::uint64_t> fit_category_keys_for_feature(const Series& column,
                                                                        const EncoderOptions& options,
                                                                        bool* active_out,
                                                                        Status* status_out,
                                                                        const char* where) {
  if (active_out) *active_out = true;
  if (status_out) *status_out = Status::success();

  std::vector<std::pair<std::uint64_t, std::int64_t>> ranked = category_counts(column);
  const std::size_t cap = options.max_categories > 0 ? static_cast<std::size_t>(options.max_categories) : ranked.size();
  if (ranked.size() > cap) {
    switch (options.overflow) {
      case CategoryOverflowPolicy::Error: {
        if (status_out) {
          *status_out = Status::invalid_argument(std::string(where) + " observed feature cardinality above max_categories.");
        }
        return {};
      }
      case CategoryOverflowPolicy::SkipFeature: {
        if (active_out) *active_out = false;
        ranked.clear();
        break;
      }
      case CategoryOverflowPolicy::KeepMostFrequent: {
        std::stable_sort(ranked.begin(),
                         ranked.end(),
                         [](const auto& lhs, const auto& rhs) {
                           if (lhs.second != rhs.second) return lhs.second > rhs.second;
                           return std::bit_cast<double>(lhs.first) < std::bit_cast<double>(rhs.first);
                         });
        ranked.resize(cap);
        break;
      }
    }
  }

  std::vector<std::uint64_t> keys{};
  keys.reserve(ranked.size());
  for (const auto& [key, _count] : ranked) keys.push_back(key);
  std::sort(keys.begin(), keys.end(), [](std::uint64_t a, std::uint64_t b) {
    return std::bit_cast<double>(a) < std::bit_cast<double>(b);
  });
  return keys;
}

template <class EncoderOptions>
[[nodiscard]] StatusOr<std::vector<std::vector<std::uint64_t>>> fit_category_keys(const Table& table,
                                                                                   const EncoderOptions& options,
                                                                                   const char* where) {
  std::vector<std::vector<std::uint64_t>> keys(static_cast<std::size_t>(table.features));
  for (std::int64_t f = 0; f < table.features; ++f) {
    bool active = true;
    Status status = Status::success();
    auto fitted = fit_category_keys_for_feature(table.x.select(1, f), options, &active, &status, where);
    if (!status.ok()) return StatusOr<std::vector<std::vector<std::uint64_t>>>(std::move(status));
    if (!active) fitted.clear();
    keys[static_cast<std::size_t>(f)] = std::move(fitted);
  }
  return StatusOr<std::vector<std::vector<std::uint64_t>>>(std::move(keys));
}

template <class EncoderOptions>
[[nodiscard]] StatusOr<Series> map_index_like(const Table& table,
                                              const std::vector<std::vector<std::uint64_t>>& category_keys,
                                              const EncoderOptions& options,
                                              const InferOptions& infer_options,
                                              const char* where) {
  const double base = options.one_based ? 1.0 : 0.0;
  const ScalarType type = table.x.scalar_type();
  std::vector<Series> columns{};
  for (std::int64_t f = 0; f < table.features; ++f) {
    const auto& keys = category_keys[static_cast<std::size_t>(f)];
    const Series codes = category_codes(table.x.select(1, f), keys);
    const Series unknown = codes.lt(0.0);
    double bucket = std::numeric_limits<double>::quiet_NaN();
    if (any_unseen(codes)) {
      switch (infer_options.unknown_categorical) {
        case UnknownCategoryPolicy::Error:
          return StatusOr<Series>(Status::invalid_argument(std::string(where) + " saw unknown category during map()."));
        case UnknownCategoryPolicy::MissingBucket:
          if (options.include_unknown_bucket) bucket = base + static_cast<double>(keys.size());
          break;
        case UnknownCategoryPolicy::Ignore:
          break;
      }
    }
    const Series known = codes.to(type) + base;
    columns.push_back(pluss::series::where(unknown, pluss::series::full_like(known, bucket), known).reshape({table.samples, 1}));
  }
  std::vector<Series> rest(columns.begin() + 1, columns.end());
  return StatusOr<Series>(from_table(table, columns.front().unite(rest, 1)));
}

} // namespace

OrdinalEncoder::OrdinalEncoder(OrdinalEncoderOptions options) : options_(options) {}

bool OrdinalEncoder::trained() const noexcept { return trained_; }

Status OrdinalEncoder::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status max_cat_status = validate_max_categories(options_.max_categories, "OrdinalEncoder");
  if (!max_cat_status.ok()) return max_cat_status;
  StatusOr<Table> table_or = to_table(batch, "OrdinalEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  auto keys_or = fit_category_keys(table, options_, "OrdinalEncoder::learn");
  if (!keys_or.ok()) return keys_or.status();
  layout_ = table.layout;
  feature_count_ = table.features;
  category_keys_ = keys_or.move_value();
  trained_ = true;
  return Status::success();
}

Status OrdinalEncoder::learn(const pluss::table::Shelf& feature, const TrainOptions& options) {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "OrdinalEncoder::learn(Shelf)");
  if (!batch_or.ok()) return batch_or.status();
  return learn(batch_or.value(), options);
}

StatusOr<Series> OrdinalEncoder::map(const FeatureBatch& batch, const InferOptions& options) const {
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "OrdinalEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "OrdinalEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  return map_index_like(table_or.value(), category_keys_, options_, options, "OrdinalEncoder::map");
}

StatusOr<Series> OrdinalEncoder::map(const pluss::table::Shelf& feature, const InferOptions& options) const {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "OrdinalEncoder::map(Shelf)");
  if (!batch_or.ok()) return StatusOr<Series>(batch_or.status());
  return map(batch_or.value(), options);
}

StatusOr<Series> OrdinalEncoder::learn_map(const FeatureBatch& batch,
                                           const TrainOptions& learn_options,
                                           const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<Series> OrdinalEncoder::learn_map(const pluss::table::Shelf& feature,
                                           const TrainOptions& learn_options,
                                           const InferOptions& infer_options) {
  Status s = learn(feature, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(feature, infer_options);
}

StatusOr<std::vector<Series>> OrdinalEncoder::dump_state() const {
  std::vector<std::int64_t> sizes{};
  sizes.reserve(category_keys_.size());
  std::vector<double> flat_values{};
  for (const auto& keys : category_keys_) {
    sizes.push_back(static_cast<std::int64_t>(keys.size()));
    for (std::uint64_t key : keys) flat_values.push_back(std::bit_cast<double>(key));
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({
          trained_ ? 1.0 : 0.0,
          static_cast<double>(static_cast<std::int64_t>(layout_)),
          static_cast<double>(feature_count_),
      }),
      state_i64(std::move(sizes)),
      state_f64(std::move(flat_values)),
  });
}

Status OrdinalEncoder::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("OrdinalEncoder::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("OrdinalEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  const auto nested = unflatten_nested(vec_f64(state[2]), vec_i64(state[1]));
  category_keys_.clear();
  category_keys_.reserve(nested.size());
  for (const auto& row : nested) {
    std::vector<std::uint64_t> keys{};
    keys.reserve(row.size());
    for (double v : row) keys.push_back(key_for_value(v));
    category_keys_.push_back(std::move(keys));
  }
  if (!trained_) category_keys_.clear();
  return Status::success();
}

LabelEncoder::LabelEncoder(LabelEncoderOptions options) : options_(options) {}

bool LabelEncoder::trained() const noexcept { return trained_; }

Status LabelEncoder::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status max_cat_status = validate_max_categories(options_.max_categories, "LabelEncoder");
  if (!max_cat_status.ok()) return max_cat_status;
  StatusOr<Table> table_or = to_table(batch, "LabelEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  auto keys_or = fit_category_keys(table, options_, "LabelEncoder::learn");
  if (!keys_or.ok()) return keys_or.status();
  layout_ = table.layout;
  feature_count_ = table.features;
  category_keys_ = keys_or.move_value();
  trained_ = true;
  return Status::success();
}

Status LabelEncoder::learn(const pluss::table::Shelf& feature, const TrainOptions& options) {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "LabelEncoder::learn(Shelf)");
  if (!batch_or.ok()) return batch_or.status();
  return learn(batch_or.value(), options);
}

StatusOr<Series> LabelEncoder::map(const FeatureBatch& batch, const InferOptions& options) const {
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "LabelEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "LabelEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  return map_index_like(table_or.value(), category_keys_, options_, options, "LabelEncoder::map");
}

StatusOr<Series> LabelEncoder::map(const pluss::table::Shelf& feature, const InferOptions& options) const {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "LabelEncoder::map(Shelf)");
  if (!batch_or.ok()) return StatusOr<Series>(batch_or.status());
  return map(batch_or.value(), options);
}

StatusOr<Series> LabelEncoder::learn_map(const FeatureBatch& batch,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<Series> LabelEncoder::learn_map(const pluss::table::Shelf& feature,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(feature, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(feature, infer_options);
}

StatusOr<std::vector<Series>> LabelEncoder::dump_state() const {
  std::vector<std::int64_t> sizes{};
  sizes.reserve(category_keys_.size());
  std::vector<double> flat_values{};
  for (const auto& keys : category_keys_) {
    sizes.push_back(static_cast<std::int64_t>(keys.size()));
    for (std::uint64_t key : keys) flat_values.push_back(std::bit_cast<double>(key));
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({
          trained_ ? 1.0 : 0.0,
          static_cast<double>(static_cast<std::int64_t>(layout_)),
          static_cast<double>(feature_count_),
      }),
      state_i64(std::move(sizes)),
      state_f64(std::move(flat_values)),
  });
}

Status LabelEncoder::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("LabelEncoder::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("LabelEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  const auto nested = unflatten_nested(vec_f64(state[2]), vec_i64(state[1]));
  category_keys_.clear();
  category_keys_.reserve(nested.size());
  for (const auto& row : nested) {
    std::vector<std::uint64_t> keys{};
    keys.reserve(row.size());
    for (double v : row) keys.push_back(key_for_value(v));
    category_keys_.push_back(std::move(keys));
  }
  if (!trained_) category_keys_.clear();
  return Status::success();
}

// --------------------------------------------------------------------------- //
// BaseNEncoder / HashingEncoder
//
// Both work the map path entirely in vectorized Series kernels: one elementwise
// pass builds a code column, then a small fixed number of elementwise digit /
// bucket columns are assembled with unite(). The only host-side scan is the
// one-off vocabulary fit, shared with the other categorical encoders.
// --------------------------------------------------------------------------- //
namespace {

// A single feature column as a contiguous rank-1 Float64 Series, regardless of
// the batch's observation layout.
[[nodiscard]] Series encoder_feature_column_(const FeatureBatch& batch, std::int64_t feature_idx) {
  const std::int64_t select_dim = batch.layout == ObservationLayout::Rows ? 1 : 0;
  const std::int64_t rows = batch.sample_count();
  const Series idx = make_index_series({feature_idx}, batch.x.platform());
  return batch.x.index_select(select_dim, idx).to(ScalarType::Float64).reshape({rows});
}

// code(row) = 0 for an unseen / missing value, else the 1-based position of the
// value in `keys`. Vectorized: one masked fused-add per fitted category.
[[nodiscard]] Series encoder_codes_(const Series& column, const std::vector<std::uint64_t>& keys) {
  const std::int64_t rows = column.numel();
  Series codes = pluss::series::zeros({rows}, ScalarType::Float64, column.platform());
  for (std::size_t position = 0; position < keys.size(); ++position) {
    const double value = std::bit_cast<double>(keys[position]);
    codes = codes.add(column.eq(value).to(ScalarType::Float64).mul(static_cast<double>(position + 1)));
  }
  return codes;
}

// Number of radix-`base` digits needed to represent codes 0..k.
[[nodiscard]] std::int64_t encoder_digit_count_(std::int64_t k, std::int64_t base) {
  if (k <= 0) return 1;
  std::int64_t digits = 0;
  std::int64_t capacity = 1;
  while (capacity <= k) {
    capacity *= base;
    ++digits;
  }
  return digits < 1 ? 1 : digits;
}

[[nodiscard]] Series encoder_finish_layout_(Series canonical_rows, const DenseMatrix& like) {
  Series out = like.layout == ObservationLayout::Rows ? std::move(canonical_rows)
                                                      : canonical_rows.transpose(0, 1);
  return out.to(like.original_platform, like.original_dtype);
}

} // namespace

BaseNEncoder::BaseNEncoder(BaseNEncoderOptions options) : options_(options) {}

bool BaseNEncoder::trained() const noexcept { return trained_; }

Status BaseNEncoder::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  if (options_.base < 2) {
    return Status::invalid_argument("BaseNEncoder requires base >= 2.");
  }
  Status max_cat_status = validate_max_categories(options_.max_categories, "BaseNEncoder");
  if (!max_cat_status.ok()) return max_cat_status;
  StatusOr<Table> table_or = to_table(batch, "BaseNEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();
  auto keys_or = fit_category_keys(table, options_, "BaseNEncoder::learn");
  if (!keys_or.ok()) return keys_or.status();
  layout_ = table.layout;
  feature_count_ = table.features;
  category_keys_ = keys_or.move_value();
  digit_counts_.assign(static_cast<std::size_t>(feature_count_), 1);
  out_feature_count_ = 0;
  for (std::int64_t f = 0; f < feature_count_; ++f) {
    const std::int64_t d = encoder_digit_count_(
        static_cast<std::int64_t>(category_keys_[static_cast<std::size_t>(f)].size()), options_.base);
    digit_counts_[static_cast<std::size_t>(f)] = d;
    out_feature_count_ += d;
  }
  trained_ = true;
  return Status::success();
}

Status BaseNEncoder::learn(const pluss::table::Shelf& feature, const TrainOptions& options) {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "BaseNEncoder::learn(Shelf)");
  if (!batch_or.ok()) return batch_or.status();
  return learn(batch_or.value(), options);
}

StatusOr<Series> BaseNEncoder::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "BaseNEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "BaseNEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  const double base = static_cast<double>(options_.base);
  std::vector<Series> columns{};
  columns.reserve(static_cast<std::size_t>(out_feature_count_));
  for (std::int64_t f = 0; f < feature_count_; ++f) {
    const Series codes = (category_codes(table.x.select(1, f), category_keys_[static_cast<std::size_t>(f)]) + 1.0).to(table.x.scalar_type());
    const std::int64_t digits = digit_counts_[static_cast<std::size_t>(f)];
    for (std::int64_t d = 0; d < digits; ++d) {
      double divisor = 1.0;
      for (std::int64_t e = 0; e < d; ++e) divisor *= base;
      const Series shifted = codes.div(divisor).floor();          // floor(code / base^d)
      const Series digit = shifted.sub(shifted.div(base).floor().mul(base)); // shifted mod base
      columns.push_back(digit.reshape({table.samples, 1}));
    }
  }
  Series canonical = columns.front();
  for (std::size_t i = 1; i < columns.size(); ++i) canonical = canonical.unite({columns[i]}, 1);
  return StatusOr<Series>(from_table(table, canonical));
}

StatusOr<Series> BaseNEncoder::map(const pluss::table::Shelf& feature, const InferOptions& options) const {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "BaseNEncoder::map(Shelf)");
  if (!batch_or.ok()) return StatusOr<Series>(batch_or.status());
  return map(batch_or.value(), options);
}

StatusOr<Series> BaseNEncoder::learn_map(const FeatureBatch& batch,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<Series> BaseNEncoder::learn_map(const pluss::table::Shelf& feature,
                                         const TrainOptions& learn_options,
                                         const InferOptions& infer_options) {
  Status s = learn(feature, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(feature, infer_options);
}

HashingEncoder::HashingEncoder(HashingEncoderOptions options) : options_(options) {}

bool HashingEncoder::trained() const noexcept { return trained_; }

Status HashingEncoder::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  if (options_.n_components < 1) {
    return Status::invalid_argument("HashingEncoder requires n_components >= 1.");
  }
  StatusOr<Table> table_or = to_table(batch, "HashingEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  layout_ = table_or.value().layout;
  feature_count_ = table_or.value().features;
  trained_ = true;
  return Status::success();
}

Status HashingEncoder::learn(const pluss::table::Shelf& feature, const TrainOptions& options) {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "HashingEncoder::learn(Shelf)");
  if (!batch_or.ok()) return batch_or.status();
  return learn(batch_or.value(), options);
}

StatusOr<Series> HashingEncoder::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "HashingEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "HashingEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();
  if (table.x.platform() == ::pluss::Platform::MPS) {
    // The hash needs 64-bit arithmetic, which MPS does not have, and a shorter type would put values in other buckets.
    // So the features make one round trip: hashed on the host in 64-bit, the counts returned to where they came from.
    FeatureBatch on_host{.x = batch.x.to(pluss::pCPU, ScalarType::Float64), .layout = batch.layout};
    StatusOr<Series> hashed = map(on_host, options);
    if (!hashed.ok()) return hashed;
    return StatusOr<Series>(hashed.value().to(batch.x.platform(), wide_for(batch.x)));
  }
  const double components = static_cast<double>(options_.n_components);
  const double golden = 0.6180339887498949;
  const double seed_offset = static_cast<double>(options_.seed % 1000000ULL) * 0.7548776662466927;
  std::vector<Series> columns{};
  columns.reserve(static_cast<std::size_t>(feature_count_ * options_.n_components));
  for (std::int64_t f = 0; f < feature_count_; ++f) {
    const Series column = encoder_feature_column_(batch, f);
    const Series hashed = column.mul(golden).add(seed_offset);
    const Series frac = hashed.sub(hashed.floor());                 // [0, 1); NaN -> NaN row
    const Series bucket = frac.mul(components).floor().clamp_max(components - 1.0);
    for (std::int64_t j = 0; j < options_.n_components; ++j) {
      columns.push_back(bucket.eq(static_cast<double>(j)).to(ScalarType::Float64).reshape({table.samples, 1}));
    }
  }
  Series canonical = columns.front();
  for (std::size_t i = 1; i < columns.size(); ++i) canonical = canonical.unite({columns[i]}, 1);
  return StatusOr<Series>(from_table(table, canonical));
}

StatusOr<Series> HashingEncoder::map(const pluss::table::Shelf& feature, const InferOptions& options) const {
  StatusOr<FeatureBatch> batch_or = single_feature_batch_from_shelf(feature, "HashingEncoder::map(Shelf)");
  if (!batch_or.ok()) return StatusOr<Series>(batch_or.status());
  return map(batch_or.value(), options);
}

StatusOr<Series> HashingEncoder::learn_map(const FeatureBatch& batch,
                                           const TrainOptions& learn_options,
                                           const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(batch, infer_options);
}

StatusOr<Series> HashingEncoder::learn_map(const pluss::table::Shelf& feature,
                                           const TrainOptions& learn_options,
                                           const InferOptions& infer_options) {
  Status s = learn(feature, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return map(feature, infer_options);
}

StatusOr<std::vector<Series>> BaseNEncoder::dump_state() const {
  std::vector<std::int64_t> sizes{};
  std::vector<double> flat_keys{};
  sizes.reserve(category_keys_.size());
  for (const auto& keys : category_keys_) {
    sizes.push_back(static_cast<std::int64_t>(keys.size()));
    for (std::uint64_t key : keys) flat_keys.push_back(std::bit_cast<double>(key));
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({
          trained_ ? 1.0 : 0.0,
          static_cast<double>(static_cast<std::int64_t>(layout_)),
          static_cast<double>(feature_count_),
          static_cast<double>(out_feature_count_),
          static_cast<double>(options_.base),
      }),
      state_i64(std::move(sizes)),
      state_f64(std::move(flat_keys)),
      state_i64(digit_counts_),
  });
}

Status BaseNEncoder::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 4) return Status::invalid_argument("BaseNEncoder::load_state expects 4 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 5) return Status::invalid_argument("BaseNEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  out_feature_count_ = static_cast<std::int64_t>(meta[3]);
  options_.base = static_cast<std::int64_t>(meta[4]);

  const auto nested = unflatten_nested(vec_f64(state[2]), vec_i64(state[1]));
  category_keys_.clear();
  category_keys_.reserve(nested.size());
  for (const auto& row : nested) {
    std::vector<std::uint64_t> keys{};
    keys.reserve(row.size());
    for (double v : row) keys.push_back(key_for_value(v));
    category_keys_.push_back(std::move(keys));
  }
  digit_counts_ = vec_i64(state[3]);
  if (!trained_) {
    category_keys_.clear();
    digit_counts_.clear();
  }
  return Status::success();
}

StatusOr<std::vector<Series>> HashingEncoder::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({
          trained_ ? 1.0 : 0.0,
          static_cast<double>(static_cast<std::int64_t>(layout_)),
          static_cast<double>(feature_count_),
      }),
  });
}

Status HashingEncoder::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 1) return Status::invalid_argument("HashingEncoder::load_state expects 1 state tensor.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("HashingEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  return Status::success();
}

// --------------------------------------------------------------------------- //
// SupervisedEncoderBase / TargetEncoder / WOEEncoder
// --------------------------------------------------------------------------- //
namespace {

// Options shim so fit_category_keys<> can be reused for the supervised encoders.
struct SupervisedFitOptions {
  std::int64_t max_categories = 0;
  CategoryOverflowPolicy overflow = CategoryOverflowPolicy::KeepMostFrequent;
};

} // namespace

Status SupervisedEncoderBase::learn(const FeatureBatch&, const TrainOptions&) {
  return Status::invalid_argument(std::string(encoder_name_())
                                  + " is supervised; provide a target via learn_supervised() or attach it as a stage in Flow::learn(labeled_batch).");
}

StatusOr<Series> SupervisedEncoderBase::learn_map(const FeatureBatch&, const TrainOptions&, const InferOptions&) {
  return StatusOr<Series>(Status::invalid_argument(std::string(encoder_name_())
                          + " is supervised; it has no target-free learn_map()."));
}

Status SupervisedEncoderBase::learn_supervised(const FeatureBatch& batch,
                                               const Series& target,
                                               const TrainOptions& options) {
  (void)options;
  Status max_cat_status = validate_max_categories(max_categories_(), encoder_name_());
  if (!max_cat_status.ok()) return max_cat_status;

  StatusOr<Table> table_or = to_table(batch, "SupervisedEncoder::learn");
  if (!table_or.ok()) return table_or.status();
  const Table table = table_or.move_value();

  if (!target.defined() || target.numel() != table.samples) {
    return Status::shape_mismatch(std::string(encoder_name_()) + " target length must match the sample count.");
  }
  const Series y = target.to(table.x.platform(), table.x.scalar_type()).reshape({table.samples});

  const SupervisedFitOptions fit_options{.max_categories = max_categories_(), .overflow = overflow_()};
  auto keys_or = fit_category_keys(table, fit_options, encoder_name_());
  if (!keys_or.ok()) return keys_or.status();

  layout_ = table.layout;
  feature_count_ = table.features;
  category_keys_ = keys_or.move_value();
  category_values_.assign(static_cast<std::size_t>(feature_count_), {});
  unknown_values_.assign(static_cast<std::size_t>(feature_count_), 0.0);

  for (std::int64_t f = 0; f < feature_count_; ++f) {
    const Series column = table.x.select(1, f);
    std::vector<double> values{};
    double unknown = 0.0;
    Status s = fit_feature_values_(column, y, category_keys_[static_cast<std::size_t>(f)], values, unknown);
    if (!s.ok()) return s;
    category_values_[static_cast<std::size_t>(f)] = std::move(values);
    unknown_values_[static_cast<std::size_t>(f)] = unknown;
  }
  trained_ = true;
  return Status::success();
}

StatusOr<Series> SupervisedEncoderBase::map(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  Status ready = validate_trained_input(trained_, layout_, feature_count_, batch, "SupervisedEncoder::map");
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));
  StatusOr<Table> table_or = to_table(batch, "SupervisedEncoder::map");
  if (!table_or.ok()) return StatusOr<Series>(table_or.status());
  const Table table = table_or.move_value();

  std::vector<Series> columns{};
  columns.reserve(static_cast<std::size_t>(feature_count_));
  for (std::int64_t f = 0; f < feature_count_; ++f) {
    const Series codes = category_codes(table.x.select(1, f), category_keys_[static_cast<std::size_t>(f)]);
    std::vector<double> values{unknown_values_[static_cast<std::size_t>(f)]};
    values.insert(values.end(), category_values_[static_cast<std::size_t>(f)].begin(), category_values_[static_cast<std::size_t>(f)].end());
    const std::int64_t size = static_cast<std::int64_t>(values.size());
    const Series lookup = pluss::make_series(std::move(values), {size}, prep_work_config()).to(table.x.platform(), table.x.scalar_type());
    columns.push_back(lookup.gather(0, (codes + 1).reshape({table.samples})).reshape({table.samples, 1}));
  }
  std::vector<Series> rest(columns.begin() + 1, columns.end());
  return StatusOr<Series>(from_table(table, columns.front().unite(rest, 1)));
}

StatusOr<std::vector<Series>> SupervisedEncoderBase::dump_state() const {
  std::vector<std::int64_t> sizes{};
  std::vector<double> flat_keys{};
  std::vector<double> flat_values{};
  sizes.reserve(category_keys_.size());
  for (std::size_t f = 0; f < category_keys_.size(); ++f) {
    sizes.push_back(static_cast<std::int64_t>(category_keys_[f].size()));
    for (std::uint64_t key : category_keys_[f]) flat_keys.push_back(std::bit_cast<double>(key));
    for (double v : category_values_[f]) flat_values.push_back(v);
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({
          trained_ ? 1.0 : 0.0,
          static_cast<double>(static_cast<std::int64_t>(layout_)),
          static_cast<double>(feature_count_),
      }),
      state_i64(std::move(sizes)),
      state_f64(std::move(flat_keys)),
      state_f64(std::move(flat_values)),
      state_f64(unknown_values_),
  });
}

Status SupervisedEncoderBase::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 5) return Status::invalid_argument("SupervisedEncoder::load_state expects 5 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("SupervisedEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);

  const auto sizes = vec_i64(state[1]);
  const auto flat_keys = unflatten_nested(vec_f64(state[2]), sizes);
  const auto flat_values = unflatten_nested(vec_f64(state[3]), sizes);
  category_keys_.clear();
  category_values_.clear();
  category_keys_.reserve(flat_keys.size());
  category_values_.reserve(flat_values.size());
  for (std::size_t f = 0; f < flat_keys.size(); ++f) {
    std::vector<std::uint64_t> keys{};
    keys.reserve(flat_keys[f].size());
    for (double v : flat_keys[f]) keys.push_back(key_for_value(v));
    category_keys_.push_back(std::move(keys));
    category_values_.push_back(f < flat_values.size() ? flat_values[f] : std::vector<double>{});
  }
  unknown_values_ = vec_f64(state[4]);
  if (!trained_) {
    category_keys_.clear();
    category_values_.clear();
    unknown_values_.clear();
  }
  return Status::success();
}

namespace {

// Per category key: the sum of the target and the row count, over rows where neither value is NaN.
struct CategoryStat {
  std::vector<double> sum{};
  std::vector<double> count{};
};

[[nodiscard]] CategoryStat accumulate_category_stats_(const Series& column,
                                                      const Series& target,
                                                      const std::vector<std::uint64_t>& keys) {
  const std::int64_t slots = static_cast<std::int64_t>(keys.size());
  const Series codes = category_codes(column, keys);
  const Series valid = codes.ge(0.0).logical_and(target.isnan().logical_not());
  const Series slot = pluss::series::where(valid, codes, pluss::series::full_like(codes, static_cast<double>(slots)));
  const Series zero = pluss::series::zeros({slots + 1}, column.scalar_type(), column.platform());
  const Series sums = zero.scatter_add(0, slot, pluss::series::where(valid, target, pluss::series::zeros_like(target)));
  const Series counts = zero.scatter_add(0, slot, valid.to(column.scalar_type()));
  const ::pluss::detail::ResultRead reading;
  CategoryStat stat{};
  stat.sum = vec_f64(sums.slice(0, 0, slots));
  stat.count = vec_f64(counts.slice(0, 0, slots));
  return stat;
}

} // namespace

Status TargetEncoder::fit_feature_values_(const Series& column,
                                          const Series& target,
                                          const std::vector<std::uint64_t>& keys,
                                          std::vector<double>& values_out,
                                          double& unknown_out) {
  const Series seen = seen_in(target);
  const double prior_count = seen.to(target.scalar_type()).sum().item<double>();
  const double prior_sum = pluss::series::where(seen, target, pluss::series::zeros_like(target)).sum().item<double>();
  const double prior = prior_count > 0.0 ? prior_sum / prior_count : 0.0;
  unknown_out = prior;

  const double m = options_.smoothing;
  const CategoryStat stats = accumulate_category_stats_(column, target, keys);
  values_out.assign(keys.size(), prior);
  for (std::size_t k = 0; k < keys.size(); ++k) {
    values_out[k] = (stats.sum[k] + m * prior) / (stats.count[k] + m);
  }
  return Status::success();
}

Status WOEEncoder::fit_feature_values_(const Series& column,
                                       const Series& target,
                                       const std::vector<std::uint64_t>& keys,
                                       std::vector<double>& values_out,
                                       double& unknown_out) {
  const Series seen = seen_in(target);
  const Series other = target.ne(0.0).logical_and(target.ne(1.0)).logical_and(seen);
  if (other.to(ScalarType::Int64).sum().item<std::int64_t>() > 0) {
    return Status::invalid_argument("WOEEncoder requires a binary 0/1 target.");
  }
  const double total_pos = pluss::series::where(seen, target, pluss::series::zeros_like(target)).sum().item<double>();
  const double total = seen.to(target.scalar_type()).sum().item<double>();
  const double total_neg = total - total_pos;
  const double reg = options_.regularization;
  unknown_out = 0.0;

  const CategoryStat stats = accumulate_category_stats_(column, target, keys);
  values_out.assign(keys.size(), 0.0);
  for (std::size_t k = 0; k < keys.size(); ++k) {
    const double pos = stats.sum[k];
    const double neg = stats.count[k] - pos;
    const double numerator = (pos + reg) / (total_pos + 2.0 * reg);
    const double denominator = (neg + reg) / (total_neg + 2.0 * reg);
    values_out[k] = (numerator > 0.0 && denominator > 0.0) ? std::log(numerator / denominator) : 0.0;
  }
  return Status::success();
}

OutlierIsolator::OutlierIsolator(OutlierIsolatorOptions options) : options_(options) {}

bool OutlierIsolator::learned() const noexcept { return learned_; }

Status OutlierIsolator::validate_options_() const {
  Status estimators_status = validate_estimators(options_.estimators, "OutlierIsolator");
  if (!estimators_status.ok()) return estimators_status;

  if (!options_.max_samples_auto) {
    Status max_samples_status = validate_max_samples(options_.max_samples, "OutlierIsolator");
    if (!max_samples_status.ok()) return max_samples_status;
  }

  Status max_features_status = validate_max_features_ratio(options_.max_features_ratio, "OutlierIsolator");
  if (!max_features_status.ok()) return max_features_status;

  if (!options_.contamination_auto) {
    Status contamination_status = validate_contamination(options_.contamination, "OutlierIsolator");
    if (!contamination_status.ok()) return contamination_status;
  }

  return Status::success();
}

namespace {

// The features as rows in 32-bit values (what the reference isolates on), in the working type, where the caller put them.
struct IsolationData {
  Series rows = pluss::series::undefined();
  std::int64_t sample_count{0};
  std::int64_t feature_count{0};
  ObservationLayout layout{ObservationLayout::Rows};
};

[[nodiscard]] StatusOr<IsolationData> isolation_data(const FeatureBatch& batch, const char* where) {
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<IsolationData>(std::move(check));
  if (batch.x.dim() != 2) {
    return StatusOr<IsolationData>(Status::shape_mismatch(std::string(where) + " requires rank-2 feature matrices."));
  }
  IsolationData out{};
  out.layout = batch.layout;
  out.sample_count = batch.sample_count();
  out.feature_count = batch.feature_count();
  Series rows = batch.x.to(ScalarType::Float32).to(wide_for(batch.x));
  if (batch.layout == ObservationLayout::Columns) rows = rows.transpose(0, 1);
  out.rows = rows.contiguous();
  return StatusOr<IsolationData>(std::move(out));
}

// A host number as the largest value of the data's type that is not above it: comparing against this in a shorter type
// gives the answer the comparison against the number itself gives.
[[nodiscard]] double floor_in(double value, ScalarType type) {
  if (type == ScalarType::Float64) return value;
  float f = static_cast<float>(value);
  if (static_cast<double>(f) > value) f = std::nextafter(f, -std::numeric_limits<float>::infinity());
  return static_cast<double>(f);
}

[[nodiscard]] Series ids_on(const std::vector<std::int64_t>& ids, Platform platform) {
  return pluss::make_series(ids, {static_cast<std::int64_t>(ids.size())},
                            Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU)).to(platform);
}

} // namespace

Status OutlierIsolator::learn(const FeatureBatch& batch, const TrainOptions& options) {
  (void)options;
  Status options_status = validate_options_();
  if (!options_status.ok()) return options_status;

  StatusOr<IsolationData> matrix_or = isolation_data(batch, "OutlierIsolator::learn");
  if (!matrix_or.ok()) return matrix_or.status();
  const IsolationData matrix = matrix_or.move_value();

  if (matrix.sample_count < 2) {
    return Status::invalid_argument("OutlierIsolator::learn requires at least 2 samples.");
  }

  layout_ = matrix.layout;
  feature_count_ = matrix.feature_count;
  max_samples_used_ = options_.max_samples_auto ? std::min<std::int64_t>(256, matrix.sample_count)
                                                : std::min<std::int64_t>(options_.max_samples, matrix.sample_count);
  max_samples_used_ = std::max<std::int64_t>(1, max_samples_used_);

  const auto max_features_raw = static_cast<std::int64_t>(
      std::floor(options_.max_features_ratio * static_cast<double>(feature_count_)));
  max_features_used_ = std::clamp<std::int64_t>(max_features_raw, 1, feature_count_);

  const std::int64_t depth_base = std::max<std::int64_t>(2, max_samples_used_);
  max_depth_ = static_cast<std::int64_t>(std::ceil(std::log2(static_cast<double>(depth_base))));

  NumpyRandomState global_rng(static_cast<std::uint32_t>(compose_seed(options_.random)));
  const Platform where_data = matrix.rows.platform();
  const ScalarType data_type = matrix.rows.scalar_type();
  std::vector<std::int64_t> all_features(static_cast<std::size_t>(feature_count_));
  std::iota(all_features.begin(), all_features.end(), std::int64_t{0});

  forest_.clear();
  forest_.reserve(static_cast<std::size_t>(options_.estimators));

  for (std::int64_t tree_idx = 0; tree_idx < options_.estimators; ++tree_idx) {
    const std::int64_t tree_seed = randint_max_int(global_rng);
    NumpyRandomState bagging_rng(static_cast<std::uint32_t>(tree_seed));
    NumpyRandomState estimator_rng(static_cast<std::uint32_t>(tree_seed));
    std::uint32_t splitter_seed = static_cast<std::uint32_t>(randint_max_int(estimator_rng));

    std::vector<std::int64_t> sampled_rows{};
    sampled_rows.reserve(static_cast<std::size_t>(max_samples_used_));
    if (options_.bootstrap) {
      for (std::int64_t i = 0; i < max_samples_used_; ++i) {
        sampled_rows.push_back(bagging_rng.randint_exclusive(matrix.sample_count));
      }
    } else {
      sampled_rows = sample_without_replacement(matrix.sample_count, max_samples_used_, bagging_rng);
      std::sort(sampled_rows.begin(), sampled_rows.end());
    }

    std::vector<std::int64_t> feature_subset{};
    if (max_features_used_ >= feature_count_) {
      feature_subset = all_features;
    } else {
      feature_subset = sample_without_replacement(feature_count_, max_features_used_, bagging_rng);
    }

    IsolationTree tree{};
    auto add_leaf = [&tree](std::int64_t n_rows) -> std::int32_t {
      const std::int32_t node = static_cast<std::int32_t>(tree.split_feature.size());
      tree.split_feature.push_back(-1);
      tree.split_value.push_back(0.0);
      tree.left_child.push_back(-1);
      tree.right_child.push_back(-1);
      tree.node_size.push_back(static_cast<std::int32_t>(std::max<std::int64_t>(0, n_rows)));
      tree.missing_go_left.push_back(0);
      return node;
    };

    std::vector<std::int64_t> splitter_features = feature_subset;
    std::vector<std::int64_t> constant_features = feature_subset;
    constexpr std::size_t kPerNodeMaxFeatures = 1; // ExtraTreeRegressor(max_features=1)

    // A node's rows are ids held where the data is; only their count is known here.
    std::function<std::int32_t(const Series&, std::int64_t, std::int64_t, std::size_t)> build =
        [&](const Series& rows,
            std::int64_t row_count,
            std::int64_t depth,
            std::size_t n_known_constants_initial) -> std::int32_t {
      if (row_count == 0) return add_leaf(0);
      if (depth >= max_depth_ || row_count <= 1) {
        return add_leaf(row_count);
      }

      std::int64_t split_feature = -1;
      double split_min = 0.0;
      double split_max = 0.0;
      if (splitter_features.empty()) {
        return add_leaf(row_count);
      }
      n_known_constants_initial = std::min<std::size_t>(n_known_constants_initial, splitter_features.size());

      std::size_t f_i = splitter_features.size();
      std::size_t n_found_constants = 0;
      std::size_t n_drawn_constants = 0;
      std::size_t n_known_constants = n_known_constants_initial;
      std::size_t n_total_constants = n_known_constants;
      std::size_t n_visited_features = 0;

      auto restore_constant_prefix = [&]() {
        for (std::size_t i = 0; i < n_known_constants_initial; ++i) {
          splitter_features[i] = constant_features[i];
        }
        for (std::size_t i = 0; i < n_found_constants; ++i) {
          constant_features[n_known_constants_initial + i] = splitter_features[n_known_constants_initial + i];
        }
      };

      while (f_i > n_total_constants &&
             (n_visited_features < kPerNodeMaxFeatures ||
              n_visited_features <= n_found_constants + n_drawn_constants)) {
        ++n_visited_features;
        std::int64_t f_j_i64 = sklearn_rand_int(
            static_cast<std::int64_t>(n_drawn_constants),
            static_cast<std::int64_t>(f_i - n_found_constants),
            splitter_seed);
        std::size_t f_j = static_cast<std::size_t>(f_j_i64);
        if (f_j < n_known_constants) {
          std::swap(splitter_features[n_drawn_constants], splitter_features[f_j]);
          ++n_drawn_constants;
          continue;
        }
        f_j += n_found_constants;
        const std::int64_t f = splitter_features[f_j];
        const Series node_values = matrix.rows.select(1, f).index_select(0, rows);
        const Series node_missing = node_values.isnan();
        const Series node_present = node_missing.logical_not();
        const double inf = std::numeric_limits<double>::infinity();
        const double minv = value_of(pluss::series::where(node_present, node_values, pluss::series::full_like(node_values, inf)).min());
        const double maxv = value_of(pluss::series::where(node_present, node_values, pluss::series::full_like(node_values, -inf)).max());
        const std::int64_t non_missing = static_cast<std::int64_t>(value_of(node_present.to(ScalarType::Int64).sum()));
        const std::int64_t missing_count = row_count - non_missing;
        constexpr double kFeatureThreshold = 1e-7;
        const bool all_missing = non_missing == 0;
        const bool effectively_constant_no_missing = (!all_missing) && (maxv <= minv + kFeatureThreshold) && (missing_count == 0);
        if (all_missing || effectively_constant_no_missing) {
          std::swap(splitter_features[f_j], splitter_features[n_total_constants]);
          ++n_found_constants;
          ++n_total_constants;
          continue;
        }
        f_i -= 1;
        std::swap(splitter_features[f_i], splitter_features[f_j]);
        split_feature = f;
        split_min = minv;
        split_max = maxv;
        break;
      }
      if (split_feature < 0) {
        restore_constant_prefix();
        return add_leaf(row_count);
      }

      double split_value = sklearn_rand_uniform(split_min, split_max, splitter_seed);
      if (split_value == split_max) split_value = split_min;
      const Series split_values = matrix.rows.select(1, split_feature).index_select(0, rows);
      const Series split_missing = split_values.isnan();
      std::int64_t missing_total = static_cast<std::int64_t>(value_of(split_missing.to(ScalarType::Int64).sum()));
      std::uint8_t missing_go_left = 0;
      if (missing_total > 0) {
        missing_go_left = static_cast<std::uint8_t>(sklearn_rand_int(0, 2, splitter_seed));
      }
      const Series to_left =
          pluss::series::where(split_missing, pluss::series::full_like(split_values, missing_go_left ? 1.0 : 0.0),
                               split_values.le(floor_in(split_value, data_type)).to(data_type));
      const std::int64_t left_count = static_cast<std::int64_t>(value_of(to_left.sum()));
      const std::int64_t right_count = row_count - left_count;
      const std::int64_t missing_rows_count = missing_total;

      if (left_count == 0 || right_count == 0) {
        restore_constant_prefix();
        return add_leaf(row_count);
      }
      const Series order = to_left.mul(-1.0).add(1.0).argsort(0, false, true);  // lefts first, rows keeping their order
      const Series ordered = rows.index_select(0, order);
      const Series left_rows = ordered.slice(0, 0, left_count).contiguous();
      const Series right_rows = ordered.slice(0, left_count, row_count).contiguous();

      const std::int32_t node = add_leaf(row_count);
      tree.split_feature[static_cast<std::size_t>(node)] = static_cast<std::int32_t>(split_feature);
      tree.split_value[static_cast<std::size_t>(node)] = split_value;
      if (missing_rows_count == 0) {
        tree.missing_go_left[static_cast<std::size_t>(node)] =
            static_cast<std::uint8_t>(left_count > right_count);
      } else {
        tree.missing_go_left[static_cast<std::size_t>(node)] = missing_go_left;
      }
      restore_constant_prefix();
      tree.left_child[static_cast<std::size_t>(node)] = build(left_rows, left_count, depth + 1, n_total_constants);
      tree.right_child[static_cast<std::size_t>(node)] = build(right_rows, right_count, depth + 1, n_total_constants);
      return node;
    };

    (void)build(ids_on(sampled_rows, where_data), static_cast<std::int64_t>(sampled_rows.size()), 0, 0);
    forest_.push_back(std::move(tree));
  }

  learned_ = true;
  offset_ = -0.5; // sklearn contamination='auto'
  if (!options_.contamination_auto) {
    StatusOr<Series> scores_or = score_dense_(batch.x, batch.layout, "OutlierIsolator::learn");
    if (!scores_or.ok()) {
      learned_ = false;
      forest_.clear();
      return scores_or.status();
    }
    const Series sorted_scores = scores_or.value().sort(0, false, false);
    const std::int64_t count = sorted_scores.numel();
    if (count == 1) {
      offset_ = value_of(sorted_scores);
    } else {
      const double pos = options_.contamination * static_cast<double>(count - 1);
      const auto lo = static_cast<std::int64_t>(std::floor(pos));
      const auto hi = static_cast<std::int64_t>(std::ceil(pos));
      const double low_value = value_of(sorted_scores.select(0, lo));
      if (lo == hi) {
        offset_ = low_value;
      } else {
        const double t = pos - static_cast<double>(lo);
        offset_ = low_value * (1.0 - t) + value_of(sorted_scores.select(0, hi)) * t;
      }
    }
  }

  return Status::success();
}

StatusOr<Series> OutlierIsolator::score_dense_(const Series& x,
                                               ObservationLayout layout,
                                               const char* where) const {
  FeatureBatch batch{};
  batch.x = x;
  batch.layout = layout;
  Status ready = validate_trained_input(learned_, layout_, feature_count_, batch, where);
  if (!ready.ok()) return StatusOr<Series>(std::move(ready));

  StatusOr<IsolationData> matrix_or = isolation_data(batch, where);
  if (!matrix_or.ok()) return StatusOr<Series>(matrix_or.status());
  const IsolationData matrix = matrix_or.move_value();
  if (forest_.empty()) {
    return StatusOr<Series>(Status::precondition(std::string(where) + " requires a learned forest."));
  }

  const Platform here = matrix.rows.platform();
  const ScalarType type = matrix.rows.scalar_type();
  const double norm = std::max(average_isolation_path_length(max_samples_used_), 1e-12);
  const std::int64_t n = matrix.sample_count;
  const Config config = config_like(matrix.rows);
  const Series flat = matrix.rows.reshape({n * matrix.feature_count});
  const Series row_base = pluss::series::arange(0, n, config_like(matrix.rows).with_dtype(ScalarType::Int64)).mul(matrix.feature_count);
  Series total = pluss::series::zeros({n}, config);

  for (const auto& tree : forest_) {
    const std::size_t nodes = tree.split_feature.size();
    if (nodes == 0) continue;
    std::vector<std::int64_t> feature(nodes), left(nodes), right(nodes), missing_left(nodes);
    std::vector<double> split(nodes), adjust(nodes);
    for (std::size_t i = 0; i < nodes; ++i) {
      const bool leaf = tree.split_feature[i] < 0 || tree.left_child[i] < 0 || tree.right_child[i] < 0;
      feature[i] = leaf ? -1 : tree.split_feature[i];
      left[i] = leaf ? static_cast<std::int64_t>(i) : tree.left_child[i];
      right[i] = leaf ? static_cast<std::int64_t>(i) : tree.right_child[i];
      missing_left[i] = tree.missing_go_left[i] != 0 ? 1 : 0;
      split[i] = floor_in(tree.split_value[i], type);
      adjust[i] = leaf ? average_isolation_path_length(tree.node_size[i]) : 0.0;
    }
    const Series feature_of = ids_on(feature, here);
    const Series left_of = ids_on(left, here);
    const Series right_of = ids_on(right, here);
    const Series missing_of = ids_on(missing_left, here);
    const Series split_of = pluss::make_series(split, {static_cast<std::int64_t>(nodes)}, Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU)).to(here, type);
    const Series adjust_of = pluss::make_series(adjust, {static_cast<std::int64_t>(nodes)}, Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU)).to(here, type);

    Series node = pluss::series::zeros({n}, config.with_dtype(ScalarType::Int64));
    Series depth = pluss::series::zeros({n}, config);
    for (std::int64_t step = 0; step <= max_depth_; ++step) {
      const Series f = feature_of.index_select(0, node);
      const Series at_leaf = f.lt(0);
      const Series value = flat.index_select(0, row_base.add(f.clamp(0, matrix.feature_count - 1)));
      const Series goes_left = value.le(split_of.index_select(0, node));
      const Series ahead_value = pluss::series::where(goes_left, left_of.index_select(0, node), right_of.index_select(0, node));
      const Series ahead_missing = pluss::series::where(missing_of.index_select(0, node).gt(0),
                                                        left_of.index_select(0, node), right_of.index_select(0, node));
      const Series ahead = pluss::series::where(value.isnan(), ahead_missing, ahead_value);
      node = pluss::series::where(at_leaf, node, ahead);
      depth = depth.add(at_leaf.logical_not().to(type));
    }
    total = total.add(depth.add(adjust_of.index_select(0, node)));
  }

  const Series average = total.div(static_cast<double>(forest_.size()));
  const Series scores = average.mul(-1.0 / norm).mul(0.69314718055994530942).exp().mul(-1.0);  // -2^(-path/norm)
  return StatusOr<Series>(scores);
}

StatusOr<std::vector<Series>> OutlierIsolator::dump_state() const {
  const auto f64 = [](std::vector<double> values) {
    const std::int64_t n = static_cast<std::int64_t>(values.size());
    return pluss::make_series(std::move(values), {n}, Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU));
  };
  std::vector<double> sizes, feature, value, left, right, size, missing;
  for (const IsolationTree& tree : forest_) {
    sizes.push_back(static_cast<double>(tree.split_feature.size()));
    for (const auto v : tree.split_feature) feature.push_back(static_cast<double>(v));
    for (const auto v : tree.split_value) value.push_back(v);
    for (const auto v : tree.left_child) left.push_back(static_cast<double>(v));
    for (const auto v : tree.right_child) right.push_back(static_cast<double>(v));
    for (const auto v : tree.node_size) size.push_back(static_cast<double>(v));
    for (const auto v : tree.missing_go_left) missing.push_back(static_cast<double>(v));
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      f64({learned_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)),
           static_cast<double>(feature_count_), static_cast<double>(max_samples_used_),
           static_cast<double>(max_features_used_), static_cast<double>(max_depth_), offset_,
           static_cast<double>(forest_.size())}),
      f64(std::move(sizes)), f64(std::move(feature)), f64(std::move(value)), f64(std::move(left)),
      f64(std::move(right)), f64(std::move(size)), f64(std::move(missing))});
}

Status OutlierIsolator::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 8) return Status::invalid_argument("OutlierIsolator::load_state expects 8 tensors.");
  const auto vec = [](const Series& x) {
    if (!x.defined()) return std::vector<double>{};
    return x.to(pluss::pCPU, ScalarType::Float64).reshape({x.numel()}).host<double>().array().data;
  };
  const std::vector<double> meta = vec(state[0]);
  if (meta.size() < 8) return Status::invalid_argument("OutlierIsolator::load_state invalid metadata.");
  const std::vector<double> sizes = vec(state[1]), feature = vec(state[2]), value = vec(state[3]), left = vec(state[4]),
                            right = vec(state[5]), size = vec(state[6]), missing = vec(state[7]);
  if (static_cast<std::size_t>(meta[7]) != sizes.size()) {
    return Status::invalid_argument("OutlierIsolator::load_state tree count does not match the tree sizes.");
  }
  std::vector<IsolationTree> forest(sizes.size());
  std::size_t at = 0;
  for (std::size_t t = 0; t < sizes.size(); ++t) {
    const auto nodes = static_cast<std::size_t>(sizes[t]);
    if (at + nodes > feature.size() || at + nodes > value.size() || at + nodes > left.size() || at + nodes > right.size() ||
        at + nodes > size.size() || at + nodes > missing.size()) {
      return Status::invalid_argument("OutlierIsolator::load_state tree arrays are shorter than the tree sizes.");
    }
    IsolationTree& tree = forest[t];
    for (std::size_t k = 0; k < nodes; ++k) {
      tree.split_feature.push_back(static_cast<std::int32_t>(feature[at + k]));
      tree.split_value.push_back(value[at + k]);
      tree.left_child.push_back(static_cast<std::int32_t>(left[at + k]));
      tree.right_child.push_back(static_cast<std::int32_t>(right[at + k]));
      tree.node_size.push_back(static_cast<std::int32_t>(size[at + k]));
      tree.missing_go_left.push_back(static_cast<std::uint8_t>(missing[at + k]));
    }
    at += nodes;
  }
  learned_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  max_samples_used_ = static_cast<std::int64_t>(meta[3]);
  max_features_used_ = static_cast<std::int64_t>(meta[4]);
  max_depth_ = static_cast<std::int64_t>(meta[5]);
  offset_ = meta[6];
  forest_ = std::move(forest);
  return Status::success();
}

StatusOr<Series> OutlierIsolator::score_samples(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  StatusOr<Series> scores_or = score_dense_(batch.x, batch.layout, "OutlierIsolator::score_samples");
  if (!scores_or.ok()) return StatusOr<Series>(scores_or.status());
  return StatusOr<Series>(scores_or.value().to(batch.x.platform(), wide_for(batch.x)));
}

StatusOr<Series> OutlierIsolator::infer(const FeatureBatch& batch, const InferOptions& options) const {
  (void)options;
  StatusOr<Series> scores_or = score_dense_(batch.x, batch.layout, "OutlierIsolator::infer");
  if (!scores_or.ok()) return StatusOr<Series>(scores_or.status());
  const Series scores = scores_or.move_value();
  const Series below = scores.sub(offset_).lt(0.0);
  const Series ones = pluss::series::ones({scores.numel()}, config_like(scores).with_dtype(ScalarType::Int64));
  return StatusOr<Series>(pluss::series::where(below, ones.mul(-1), ones).to(batch.x.platform(), ScalarType::Int64));
}

StatusOr<Series> OutlierIsolator::learn_infer(const FeatureBatch& batch,
                                              const TrainOptions& learn_options,
                                              const InferOptions& infer_options) {
  Status s = learn(batch, learn_options);
  if (!s.ok()) return StatusOr<Series>(std::move(s));
  return infer(batch, infer_options);
}

StatusOr<std::vector<Series>> StandardScaler::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      center_,
      scale_,
  });
}

Status StandardScaler::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("StandardScaler::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("StandardScaler::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  center_ = trained_ ? state[1] : pluss::series::undefined();
  scale_ = trained_ ? state[2] : pluss::series::undefined();
  return Status::success();
}

Status StandardScaler::place(const Placement& where) {
  return move_fitted(where, {&center_, &scale_});
}

StatusOr<std::vector<Series>> MinMaxScaler::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      data_min_,
      data_max_,
  });
}

Status MinMaxScaler::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("MinMaxScaler::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("MinMaxScaler::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  data_min_ = trained_ ? state[1] : pluss::series::undefined();
  data_max_ = trained_ ? state[2] : pluss::series::undefined();
  return Status::success();
}

Status MinMaxScaler::place(const Placement& where) {
  return move_fitted(where, {&data_min_, &data_max_});
}

StatusOr<std::vector<Series>> RobustScaler::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      center_,
      scale_,
  });
}

Status RobustScaler::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("RobustScaler::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("RobustScaler::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  center_ = trained_ ? state[1] : pluss::series::undefined();
  scale_ = trained_ ? state[2] : pluss::series::undefined();
  return Status::success();
}

Status RobustScaler::place(const Placement& where) {
  return move_fitted(where, {&center_, &scale_});
}

StatusOr<std::vector<Series>> SimpleImputer::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      fill_values_,
  });
}

Status SimpleImputer::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 2) return Status::invalid_argument("SimpleImputer::load_state expects 2 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("SimpleImputer::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  fill_values_ = trained_ ? state[1] : pluss::series::undefined();
  return Status::success();
}

Status SimpleImputer::place(const Placement& where) {
  return move_fitted(where, {&fill_values_});
}

StatusOr<std::vector<Series>> NeighborImputer::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0,
                 static_cast<double>(static_cast<std::int64_t>(layout_)),
                 static_cast<double>(feature_count_)}),
      train_values_,
      fallback_,
  });
}

Status NeighborImputer::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("NeighborImputer::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("NeighborImputer::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  train_values_ = trained_ ? state[1] : pluss::series::undefined();
  fallback_ = trained_ ? state[2] : pluss::series::undefined();
  return Status::success();
}

Status NeighborImputer::place(const Placement& where) {
  return move_fitted(where, {&train_values_, &fallback_});
}

StatusOr<std::vector<Series>> IterativeImputer::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      fallback_,
      intercept_,
      coefs_,
      solved_,
  });
}

Status IterativeImputer::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 5) return Status::invalid_argument("IterativeImputer::load_state expects 5 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("IterativeImputer::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  fallback_ = trained_ ? state[1] : pluss::series::undefined();
  intercept_ = trained_ ? state[2] : pluss::series::undefined();
  coefs_ = trained_ ? state[3] : pluss::series::undefined();
  solved_ = trained_ ? state[4] : pluss::series::undefined();
  return Status::success();
}

Status IterativeImputer::place(const Placement& where) {
  return move_fitted(where, {&fallback_, &intercept_, &coefs_, &solved_});
}

StatusOr<std::vector<Series>> VectorNormalizer::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
  });
}

Status VectorNormalizer::load_state(pluss::msharp::RangeView::Series state) {
  if (state.empty()) return Status::invalid_argument("VectorNormalizer::load_state expects metadata tensor.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("VectorNormalizer::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  return Status::success();
}

StatusOr<std::vector<Series>> MaxAbsScaler::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      scale_,
  });
}

Status MaxAbsScaler::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 2) return Status::invalid_argument("MaxAbsScaler::load_state expects 2 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("MaxAbsScaler::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  scale_ = trained_ ? state[1] : pluss::series::undefined();
  return Status::success();
}

Status MaxAbsScaler::place(const Placement& where) {
  return move_fitted(where, {&scale_});
}

StatusOr<std::vector<Series>> QuantileMap::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      counts_,
      sorted_,
  });
}

Status QuantileMap::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("QuantileMap::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("QuantileMap::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  counts_ = trained_ ? state[1] : pluss::series::undefined();
  sorted_ = trained_ ? state[2] : pluss::series::undefined();
  return Status::success();
}

Status QuantileMap::place(const Placement& where) {
  return move_fitted(where, {&counts_, &sorted_});
}

StatusOr<std::vector<Series>> PowerMap::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      lambda_,
      center_,
      scale_,
  });
}

Status PowerMap::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 4) return Status::invalid_argument("PowerMap::load_state expects 4 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("PowerMap::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  lambda_ = trained_ ? state[1] : pluss::series::undefined();
  center_ = trained_ ? state[2] : pluss::series::undefined();
  scale_ = trained_ ? state[3] : pluss::series::undefined();
  return Status::success();
}

Status PowerMap::place(const Placement& where) {
  return move_fitted(where, {&lambda_, &center_, &scale_});
}

StatusOr<std::vector<Series>> ThresholdBinarizer::dump_state() const {
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
  });
}

Status ThresholdBinarizer::load_state(pluss::msharp::RangeView::Series state) {
  if (state.empty()) return Status::invalid_argument("ThresholdBinarizer::load_state expects metadata tensor.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("ThresholdBinarizer::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  return Status::success();
}

StatusOr<std::vector<Series>> PolynomialLift::dump_state() const {
  std::vector<std::int64_t> sizes{};
  sizes.reserve(terms_.size());
  std::vector<std::int64_t> flat{};
  for (const auto& term : terms_) {
    sizes.push_back(static_cast<std::int64_t>(term.size()));
    flat.insert(flat.end(), term.begin(), term.end());
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0,
                 static_cast<double>(static_cast<std::int64_t>(layout_)),
                 static_cast<double>(feature_count_),
                 static_cast<double>(out_feature_count_)}),
      state_i64(std::move(sizes)),
      state_i64(std::move(flat)),
  });
}

Status PolynomialLift::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 3) return Status::invalid_argument("PolynomialLift::load_state expects 3 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 4) return Status::invalid_argument("PolynomialLift::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  out_feature_count_ = static_cast<std::int64_t>(meta[3]);
  terms_ = unflatten_nested_i64(vec_i64(state[2]), vec_i64(state[1]));
  if (!trained_) {
    terms_.clear();
    out_feature_count_ = 0;
  }
  return Status::success();
}

StatusOr<std::vector<Series>> OneHotEncoder::dump_state() const {
  std::vector<std::int64_t> sizes{};
  sizes.reserve(category_keys_.size());
  std::vector<double> flat_values{};
  for (const auto& keys : category_keys_) {
    sizes.push_back(static_cast<std::int64_t>(keys.size()));
    for (std::uint64_t key : keys) {
      flat_values.push_back(std::bit_cast<double>(key));
    }
  }
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0,
                 static_cast<double>(static_cast<std::int64_t>(layout_)),
                 static_cast<double>(feature_count_),
                 static_cast<double>(encoded_feature_count_)}),
      state_i64(std::move(sizes)),
      state_f64(std::move(flat_values)),
      state_i64(feature_offsets_),
      state_i64(feature_widths_),
  });
}

Status OneHotEncoder::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 5) return Status::invalid_argument("OneHotEncoder::load_state expects 5 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 4) return Status::invalid_argument("OneHotEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  encoded_feature_count_ = static_cast<std::int64_t>(meta[3]);
  const auto sizes = vec_i64(state[1]);
  const auto flat = vec_f64(state[2]);
  const auto nested = unflatten_nested(flat, sizes);
  category_keys_.clear();
  category_keys_.reserve(nested.size());
  for (const auto& row : nested) {
    std::vector<std::uint64_t> keys{};
    keys.reserve(row.size());
    for (double v : row) keys.push_back(key_for_value(v));
    category_keys_.push_back(std::move(keys));
  }
  feature_offsets_ = vec_i64(state[3]);
  feature_widths_ = vec_i64(state[4]);
  if (!trained_) {
    category_keys_.clear();
    feature_offsets_.clear();
    feature_widths_.clear();
    encoded_feature_count_ = 0;
  }
  return Status::success();
}

StatusOr<std::vector<Series>> FrequencyEncoder::dump_state() const {
  std::vector<std::int64_t> key_sizes{};
  key_sizes.reserve(category_keys_.size());
  std::vector<double> flat_keys{};
  for (const auto& keys : category_keys_) {
    key_sizes.push_back(static_cast<std::int64_t>(keys.size()));
    for (std::uint64_t key : keys) flat_keys.push_back(std::bit_cast<double>(key));
  }
  const auto freq_sizes = nested_sizes(category_freqs_);
  const auto flat_freqs = flatten_nested(category_freqs_);
  return StatusOr<std::vector<Series>>(std::vector<Series>{
      state_f64({trained_ ? 1.0 : 0.0, static_cast<double>(static_cast<std::int64_t>(layout_)), static_cast<double>(feature_count_)}),
      state_i64(std::move(key_sizes)),
      state_f64(std::move(flat_keys)),
      state_i64(freq_sizes),
      state_f64(flat_freqs),
  });
}

Status FrequencyEncoder::load_state(pluss::msharp::RangeView::Series state) {
  if (state.size() < 5) return Status::invalid_argument("FrequencyEncoder::load_state expects 5 state tensors.");
  const auto meta = vec_f64(state[0]);
  if (meta.size() < 3) return Status::invalid_argument("FrequencyEncoder::load_state invalid metadata.");
  trained_ = meta[0] > 0.5;
  layout_ = static_cast<ObservationLayout>(static_cast<std::int64_t>(meta[1]));
  feature_count_ = static_cast<std::int64_t>(meta[2]);
  const auto key_nested = unflatten_nested(vec_f64(state[2]), vec_i64(state[1]));
  category_keys_.clear();
  category_keys_.reserve(key_nested.size());
  for (const auto& row : key_nested) {
    std::vector<std::uint64_t> keys{};
    keys.reserve(row.size());
    for (double v : row) keys.push_back(key_for_value(v));
    category_keys_.push_back(std::move(keys));
  }
  category_freqs_ = unflatten_nested(vec_f64(state[4]), vec_i64(state[3]));
  if (!trained_) {
    category_keys_.clear();
    category_freqs_.clear();
  }
  return Status::success();
}

} // namespace pluss::ai::nodej::prep

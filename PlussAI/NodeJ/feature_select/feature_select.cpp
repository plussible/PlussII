#include "pluss/ai/nodej/feature_select.h"
#include "../core/dtype.h"

#include "pluss/codem/series_factory.h"
#include "../core/dtype.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <utility>
#include <vector>

namespace pluss::ai::nodej {
namespace {

[[nodiscard]] Config f64_cpu() {
  return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
}

[[nodiscard]] Config i64_cpu() {
  return Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU);
}

// The features as rows, in the working type, where the caller put them.
struct DenseRows {
  Series x = pluss::series::undefined();
  std::int64_t samples{0};
  std::int64_t features{0};
  ObservationLayout source_layout{ObservationLayout::Rows};
  Platform source_platform{pluss::pCPU};
};

[[nodiscard]] StatusOr<DenseRows> to_dense_rows_cpu(const FeatureBatch& batch, const char* where) {
  Status check = validate_features(batch);
  if (!check.ok()) return StatusOr<DenseRows>(std::move(check));
  if (batch.x.dim() != 2) {
    return StatusOr<DenseRows>(Status::shape_mismatch(std::string(where) + " requires rank-2 features."));
  }

  DenseRows out{};
  out.source_layout = batch.layout;
  out.source_platform = batch.x.platform();
  out.samples = batch.sample_count();
  out.features = batch.feature_count();

  Series rows = widen(batch.x).contiguous();
  if (batch.layout == ObservationLayout::Columns) {
    rows = rows.transpose(0, 1).contiguous();
  }
  if (rows.numel() != out.samples * out.features) {
    return StatusOr<DenseRows>(Status::shape_mismatch(std::string(where) + " encountered inconsistent feature shape."));
  }
  out.x = rows;
  return StatusOr<DenseRows>(std::move(out));
}

// The labels as one column in the working type, where the features are.
[[nodiscard]] StatusOr<Series> flat_labels(const LabeledBatch& batch, const char* where) {
  Status data_status = validate_labeled(batch);
  if (!data_status.ok()) return StatusOr<Series>(std::move(data_status));

  const Series y_flat = batch.y.to(batch.features.x.platform(), wide_on(batch.features.x.platform()))
                            .reshape({batch.y.numel()}).contiguous();
  if (has_nan(y_flat)) {
    return StatusOr<Series>(Status::invalid_argument(std::string(where) + " requires finite labels."));
  }
  return StatusOr<Series>(y_flat);
}

[[nodiscard]] StatusOr<Series> class_f_scores(const DenseRows& dense,
                                              const Series& y,
                                              bool absolute_score,
                                              const char* where) {
  if (y.numel() != dense.samples) {
    return StatusOr<Series>(Status::shape_mismatch(std::string(where) + " labels length must match sample count."));
  }
  const Series labels = y.add(0.0);  // -0 and 0 are one class
  const Series classes = labels.unique(true);
  const std::int64_t class_count = classes.numel();
  if (class_count < 2) {
    return StatusOr<Series>(Status::invalid_argument(std::string(where) + " requires at least two classes."));
  }
  constexpr double eps = 1e-15;
  const Series member = labels.reshape({dense.samples, 1}).eq(classes.reshape({1, class_count})).to(dense.x.scalar_type());
  const Series counts = member.sum(0, false).reshape({class_count, 1});              // classes x 1
  const Series overall = dense.x.mean(0, false).reshape({1, dense.features});          // 1 x features
  const Series sums = member.transpose(0, 1).matmul(dense.x);                        // classes x features
  const Series means = sums.div(counts.clamp(1.0, std::numeric_limits<double>::infinity()));
  const Series class_mean = pluss::series::where(counts.gt(0.0), means, overall.expand({class_count, dense.features}));
  const Series between = counts.mul(class_mean.sub(overall).square()).sum(0, false);   // features
  const Series within = dense.x.sub(member.matmul(class_mean)).square().sum(0, false);
  const double df_between = static_cast<double>(class_count - 1);
  const double df_within = static_cast<double>(std::max<std::int64_t>(1, dense.samples - class_count));
  const Series score = between.div(std::max(df_between, 1.0)).div(within.div(std::max(df_within, 1.0)).add(eps));
  return StatusOr<Series>(absolute_score ? score.abs() : score);
}

[[nodiscard]] StatusOr<Series> regression_f_scores(const DenseRows& dense,
                                                   const Series& y,
                                                   bool absolute_score,
                                                   const char* where) {
  if (y.numel() != dense.samples) {
    return StatusOr<Series>(Status::shape_mismatch(std::string(where) + " labels length must match sample count."));
  }
  if (dense.samples < 3) {
    return StatusOr<Series>(Status::invalid_argument(std::string(where) + " requires at least 3 samples."));
  }
  const Series centred_y = y.sub(y.mean().item<double>());
  const double y_ss = value_of(centred_y.square().sum());
  if (!(y_ss > 0.0)) {
    return StatusOr<Series>(Status::invalid_argument(std::string(where) + " requires non-constant targets."));
  }
  constexpr double eps = 1e-15;
  const double n = static_cast<double>(dense.samples);
  const Series centred = dense.x.sub(dense.x.mean(0, false).reshape({1, dense.features}));
  const Series x_ss = centred.square().sum(0, false);
  const Series xy = centred.mul(centred_y.reshape({dense.samples, 1})).sum(0, false);
  const Series r2 = xy.mul(xy).div(x_ss.add(eps).mul(y_ss + eps));
  const Series score = r2.div(r2.mul(-1.0).add(1.0 + eps)).mul(n - 2.0);
  return StatusOr<Series>(absolute_score ? score.abs() : score);
}

[[nodiscard]] StatusOr<Series> feature_scores(const DenseRows& dense,
                                              const Series& y,
                                              FeatureScoreMode mode,
                                              bool absolute_score,
                                              const char* where) {
  if (mode == FeatureScoreMode::ClassF) {
    return class_f_scores(dense, y, absolute_score, where);
  }
  if (mode == FeatureScoreMode::RegressionF) {
    return regression_f_scores(dense, y, absolute_score, where);
  }
  return StatusOr<Series>(Status::invalid_argument(std::string(where) + " received unknown FeatureScoreMode."));
}

// Best first; equal scores keep their feature order.
[[nodiscard]] Series rank_of(const Series& scores) { return scores.argsort(0, true, true); }

[[nodiscard]] StatusOr<std::int64_t> pick_count(std::int64_t feature_count, const FeaturePickOptions& options) {
  if (feature_count <= 0) {
    return StatusOr<std::int64_t>(Status::shape_mismatch("pick_features requires at least one feature."));
  }
  if (options.fraction > 0.0) {
    if (!std::isfinite(options.fraction)) {
      return StatusOr<std::int64_t>(Status::invalid_argument("pick_features fraction must be finite."));
    }
    const double frac = options.fraction <= 1.0 ? options.fraction : options.fraction / 100.0;
    if (frac <= 0.0 || frac > 1.0) {
      return StatusOr<std::int64_t>(Status::invalid_argument("pick_features fraction must be in (0, 1] or percent in (0, 100]."));
    }
    return StatusOr<std::int64_t>(std::max<std::int64_t>(1, static_cast<std::int64_t>(std::ceil(frac * static_cast<double>(feature_count)))));
  }
  if (options.top_k <= 0) {
    return StatusOr<std::int64_t>(Status::invalid_argument("pick_features top_k must be > 0 when fraction is not set."));
  }
  return StatusOr<std::int64_t>(std::min<std::int64_t>(options.top_k, feature_count));
}

} // namespace

StatusOr<FeatureBatch> take_features(const FeatureBatch& batch,
                                     pluss::msharp::RangeView::Int feature_indices) {
  if (feature_indices.empty()) {
    return StatusOr<FeatureBatch>(Status::invalid_argument("take_features requires at least one feature index."));
  }
  StatusOr<DenseRows> dense_or = to_dense_rows_cpu(batch, "take_features");
  if (!dense_or.ok()) return StatusOr<FeatureBatch>(dense_or.status());
  DenseRows dense = dense_or.move_value();

  std::vector<std::int64_t> ids(feature_indices.size());
  for (std::size_t j = 0; j < feature_indices.size(); ++j) {
    ids[j] = feature_indices[j];
    if (ids[j] < 0 || ids[j] >= dense.features) {
      return StatusOr<FeatureBatch>(Status::shape_mismatch("take_features feature index out of range."));
    }
  }
  const Series where = pluss::make_series(ids, {static_cast<std::int64_t>(ids.size())}, i64_cpu()).to(dense.source_platform);
  Series rows = dense.x.index_select(1, where).contiguous();
  if (dense.source_layout == ObservationLayout::Columns) {
    rows = rows.transpose(0, 1).contiguous();
  }
  return StatusOr<FeatureBatch>(FeatureBatch{.x = rows, .layout = dense.source_layout});
}

StatusOr<VariancePruneResult> variance_prune(const FeatureBatch& batch, double variance_floor) {
  if (!std::isfinite(variance_floor) || variance_floor < 0.0) {
    return StatusOr<VariancePruneResult>(Status::invalid_argument("variance_prune variance_floor must be finite and >= 0."));
  }
  StatusOr<DenseRows> dense_or = to_dense_rows_cpu(batch, "variance_prune");
  if (!dense_or.ok()) return StatusOr<VariancePruneResult>(dense_or.status());
  DenseRows dense = dense_or.move_value();

  const Series variance_series =
      dense.x.sub(dense.x.mean(0, false).reshape({1, dense.features})).square().mean(0, false);
  const std::vector<double> variances = host_values(variance_series);  // one number per feature
  std::vector<std::int64_t> keep{};
  keep.reserve(static_cast<std::size_t>(dense.features));
  for (std::int64_t f = 0; f < dense.features; ++f) {
    if (variances[static_cast<std::size_t>(f)] > variance_floor) keep.push_back(f);
  }

  if (keep.empty()) {
    keep.push_back(static_cast<std::int64_t>(std::max_element(variances.begin(), variances.end()) - variances.begin()));
  }

  StatusOr<FeatureBatch> reduced_or = take_features(batch, pluss::msharp::RangeView::Int(keep));
  if (!reduced_or.ok()) return StatusOr<VariancePruneResult>(reduced_or.status());

  return StatusOr<VariancePruneResult>(VariancePruneResult{
      .reduced = reduced_or.move_value(),
      .selected_feature_indices = pluss::make_series(keep, {static_cast<std::int64_t>(keep.size())}, i64_cpu()),
      .feature_variances = variance_series,
  });
}

StatusOr<FeatureRankReport> rank_features(const LabeledBatch& batch, const FeatureRankOptions& options) {
  StatusOr<DenseRows> dense_or = to_dense_rows_cpu(batch.features, "rank_features");
  if (!dense_or.ok()) return StatusOr<FeatureRankReport>(dense_or.status());
  DenseRows dense = dense_or.move_value();
  StatusOr<Series> y_or = flat_labels(batch, "rank_features");
  if (!y_or.ok()) return StatusOr<FeatureRankReport>(y_or.status());
  StatusOr<Series> scores_or =
      feature_scores(dense, y_or.value(), options.mode, options.absolute_score, "rank_features");
  if (!scores_or.ok()) return StatusOr<FeatureRankReport>(scores_or.status());

  const Series scores = scores_or.move_value();
  return StatusOr<FeatureRankReport>(FeatureRankReport{
      .scores = scores,
      .ranked_feature_indices = rank_of(scores),
  });
}

StatusOr<FeaturePickResult> pick_features(const LabeledBatch& batch, const FeaturePickOptions& options) {
  StatusOr<DenseRows> dense_or = to_dense_rows_cpu(batch.features, "pick_features");
  if (!dense_or.ok()) return StatusOr<FeaturePickResult>(dense_or.status());
  DenseRows dense = dense_or.move_value();
  StatusOr<Series> y_or = flat_labels(batch, "pick_features");
  if (!y_or.ok()) return StatusOr<FeaturePickResult>(y_or.status());
  StatusOr<Series> scores_or =
      feature_scores(dense, y_or.value(), options.mode, options.absolute_score, "pick_features");
  if (!scores_or.ok()) return StatusOr<FeaturePickResult>(scores_or.status());
  StatusOr<std::int64_t> count_or = pick_count(dense.features, options);
  if (!count_or.ok()) return StatusOr<FeaturePickResult>(count_or.status());

  const Series scores = scores_or.move_value();
  const Series ranked = rank_of(scores);
  const Series chosen = ranked.slice(0, 0, count_or.value()).contiguous();
  const std::vector<double> chosen_values = host_values(chosen);  // one id per picked feature
  std::vector<std::int64_t> selected(chosen_values.size());
  for (std::size_t i = 0; i < selected.size(); ++i) selected[i] = static_cast<std::int64_t>(chosen_values[i]);
  StatusOr<FeatureBatch> reduced_or = take_features(batch.features, pluss::msharp::RangeView::Int(selected));
  if (!reduced_or.ok()) return StatusOr<FeaturePickResult>(reduced_or.status());

  return StatusOr<FeaturePickResult>(FeaturePickResult{
      .reduced = reduced_or.move_value(),
      .selected_feature_indices = chosen,
      .scores = scores,
      .ranked_feature_indices = ranked,
  });
}

namespace {

// The top_k feature ids by `mode`, where the features are.
StatusOr<Series> top_ranked(const LabeledBatch& batch, const ScoreRankOptions& options, FeatureScoreMode mode,
                            const char* where) {
  if (options.top_k <= 0) {
    return StatusOr<Series>(Status::invalid_argument(std::string(where) + " requires ScoreRankOptions.top_k > 0."));
  }
  StatusOr<FeatureRankReport> rank_or =
      rank_features(batch, FeatureRankOptions{.mode = mode, .absolute_score = options.absolute_score});
  if (!rank_or.ok()) return StatusOr<Series>(rank_or.status());
  const Series ranked = rank_or.value().ranked_feature_indices.reshape({rank_or.value().ranked_feature_indices.numel()});
  const Series ids = ranked.slice(0, 0, std::min<std::int64_t>(options.top_k, ranked.numel())).contiguous();
  return StatusOr<Series>(ids);
}

} // namespace

StatusOr<Series> f_score_rank(const LabeledBatch& batch, const ScoreRankOptions& options) {
  return top_ranked(batch, options, FeatureScoreMode::ClassF, "f_score_rank");
}

StatusOr<Series> f_regression_rank(const LabeledBatch& batch, const ScoreRankOptions& options) {
  return top_ranked(batch, options, FeatureScoreMode::RegressionF, "f_regression_rank");
}

} // namespace pluss::ai::nodej

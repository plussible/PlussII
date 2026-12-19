#pragma once

#include "pluss/ai/lymph/common.h"
#include "pluss/ai/lymph/metrics.h"

namespace pluss::ai::lymph::models::online {

// A classifier with no options given is a logistic one; the option type's own default objective is least squares,
// which a classifier cannot use.
[[nodiscard]] inline OnlineLinearOptions default_classifier_options_() {
  OnlineLinearOptions options{};
  options.family.objective = LinearObjective::Logistic;
  return options;
}

class OnlineLinearClassifier final {
 public:
  OnlineLinearClassifier() : OnlineLinearClassifier(default_classifier_options_()) {}
  explicit OnlineLinearClassifier(OnlineLinearOptions options)
      : core_(resolve(::pluss::ai::nodej::online::make_online_linear_classifier(options), "online.make_online_linear_classifier")) {}

  explicit OnlineLinearClassifier(::pluss::ai::nodej::online::OnlineLinearClassifier core)
      : core_(std::move(core)) {}

  [[nodiscard]] bool trained() const noexcept { return core_.trained(); }
  [[nodiscard]] std::int64_t seen_samples() const noexcept { return core_.seen_samples(); }

  OnlineLinearClassifier& learn_(const LabeledBatch& batch, const TrainOptions& options = {}) {
    place_ = detail::train_place(options);
    resolve(core_.learn(detail::placed(batch, place_), detail::placed(options, place_)), "online.learn");
    return *this;
  }

  OnlineLinearClassifier& learn_(const pluss::table::DataFrame& x,
                                 const Series& y,
                                 const TrainOptions& options = {}) {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.learn_(x,y)");
    const LabeledBatch batch = labeled_from_xy_(x, y, names, "online.learn_(x,y)");
    feature_names_ = names;
    return learn_(batch, options);
  }

  OnlineLinearClassifier& learn_(const pluss::table::DataFrame& x,
                                 const pluss::table::Shelf& y,
                                 const TrainOptions& options = {}) {
    return learn_(x, as_stratify_series(y), options);
  }

  OnlineLinearClassifier& advance_(const LabeledBatch& batch, const TrainOptions& options = {}) {
    const detail::Place place = detail::train_place(options);
    PLUSS_CHECK(!core_.trained() || place == place_,
                "pluss::ai::lymph: advance_() continues where the model learned. Give it the same .platform and "
                ".precision as learn_().");
    place_ = place;
    resolve(core_.advance(detail::placed(batch, place_), detail::placed(options, place_)), "online.advance");
    return *this;
  }

  OnlineLinearClassifier& advance_(const pluss::table::DataFrame& x,
                                   const Series& y,
                                   const TrainOptions& options = {}) {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.advance_(x,y)");
    const LabeledBatch batch = labeled_from_xy_(x, y, names, "online.advance_(x,y)");
    feature_names_ = names;
    return advance_(batch, options);
  }

  OnlineLinearClassifier& advance_(const pluss::table::DataFrame& x,
                                   const pluss::table::Shelf& y,
                                   const TrainOptions& options = {}) {
    return advance_(x, as_stratify_series(y), options);
  }

  [[nodiscard]] Series infer_scores(const FeatureBatch& batch, const InferOptions& options = {}) const {
    return resolve(core_.infer_scores(detail::placed(batch, fitted_place_(options)), options), "online.infer_scores");
  }

  [[nodiscard]] Series infer_scores(const pluss::table::DataFrame& x,
                                    const InferOptions& options = {}) const {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.infer_scores(x)");
    const FeatureBatch batch = feature_from_x_(x, names, "online.infer_scores(x)");
    return infer_scores(batch, options);
  }

  [[nodiscard]] Series infer(const FeatureBatch& batch, const InferOptions& options = {}) const {
    return resolve(core_.infer(detail::placed(batch, fitted_place_(options)), options), "online.infer");
  }

  [[nodiscard]] Series infer(const pluss::table::DataFrame& x,
                             const InferOptions& options = {}) const {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.infer(x)");
    const FeatureBatch batch = feature_from_x_(x, names, "online.infer(x)");
    return infer(batch, options);
  }

  [[nodiscard]] Series assess_series(const LabeledBatch& batch, const AssessOptions& options = {}) const {
    const detail::Place place = fitted_place_(options);
    return resolve(core_.assess(detail::placed(batch, place), detail::placed(options, place)), "online.assess");
  }

  [[nodiscard]] Series assess_series(const pluss::table::DataFrame& x,
                                     const Series& y,
                                     const AssessOptions& options = {}) const {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.assess_series(x,y)");
    const LabeledBatch batch = labeled_from_xy_(x, y, names, "online.assess_series(x,y)");
    return assess_series(batch, options);
  }

  [[nodiscard]] Series assess_series(const pluss::table::DataFrame& x,
                                     const pluss::table::Shelf& y,
                                     const AssessOptions& options = {}) const {
    return assess_series(x, as_stratify_series(y), options);
  }

  [[nodiscard]] MetricReport assess(const LabeledBatch& batch, const AssessOptions& options = {}) const {
    return metric_report_from_series_(assess_series(batch, options), default_assess_metrics_(TaskKind::Classification, options));
  }

  [[nodiscard]] MetricReport assess(const pluss::table::DataFrame& x,
                                    const Series& y,
                                    const AssessOptions& options = {}) const {
    return metric_report_from_series_(assess_series(x, y, options), default_assess_metrics_(TaskKind::Classification, options));
  }

  [[nodiscard]] MetricReport assess(const pluss::table::DataFrame& x,
                                    const pluss::table::Shelf& y,
                                    const AssessOptions& options = {}) const {
    return metric_report_from_series_(assess_series(x, y, options), default_assess_metrics_(TaskKind::Classification, options));
  }

  [[nodiscard]] const ::pluss::ai::nodej::online::OnlineLinearClassifier& core() const noexcept { return core_; }
  [[nodiscard]] ::pluss::ai::nodej::online::OnlineLinearClassifier& core() noexcept { return core_; }

private:
  // An online model stays where it learned.
  template <class Options>
  [[nodiscard]] detail::Place fitted_place_(const Options& options) const {
    const detail::Place place = detail::call_place(options, place_);
    PLUSS_CHECK(place == place_, "pluss::ai::lymph: an online model infers and assesses where it learned.");
    return place;
  }

  detail::Place place_{};
  [[nodiscard]] static DataFrameBatchOptions default_data_options_(pluss::msharp::RangeView::Of<std::string> feature_names) {
    DataFrameBatchOptions options{};
    options.feature_names = copy_range_values(feature_names);
    options.layout = ObservationLayout::Rows;
    options.shelf_policy = DataShelfPolicy::CastTemporalToSeries;
    options.note_policy = DataNotePolicy::Reject;
    return options;
  }

  [[nodiscard]] static std::vector<std::string> default_series_feature_names_(const pluss::table::DataFrame& frame,
                                                                               const char* where) {
    const auto names = frame.feataxis().series().features();
    if (names.empty()) {
      ::pluss::throw_error(std::string(where) + ": input DataFrame has no Series features.");
    }
    return names;
  }

  [[nodiscard]] static FeatureBatch feature_from_x_(const pluss::table::DataFrame& x,
                                                    pluss::msharp::RangeView::Of<std::string> names,
                                                    const char* where) {
    return resolve(feature_batch_from_dataframe(x, default_data_options_(names)), std::string(where) + ".feature_batch_from_dataframe");
  }

  [[nodiscard]] static LabeledBatch labeled_from_xy_(const pluss::table::DataFrame& x,
                                                     const Series& y,
                                                     pluss::msharp::RangeView::Of<std::string> names,
                                                     const char* where) {
    const FeatureBatch x_batch = feature_from_x_(x, names, where);
    LabeledBatch batch{
        .features = x_batch,
        .y = y.to(x_batch.x.platform(), ScalarType::Float64).reshape({x_batch.sample_count()}),
        .sample_weights = pluss::series::undefined(),
    };
    resolve(validate_labeled(batch), std::string(where) + ".validate_labeled");
    return batch;
  }

  ::pluss::ai::nodej::online::OnlineLinearClassifier core_{};
  std::vector<std::string> feature_names_{};
};

class OnlineLinearRegressor final {
 public:
  explicit OnlineLinearRegressor(OnlineLinearOptions options = {})
      : core_(resolve(::pluss::ai::nodej::online::make_online_linear_regressor(options), "online.make_online_linear_regressor")) {}

  explicit OnlineLinearRegressor(::pluss::ai::nodej::online::OnlineLinearRegressor core)
      : core_(std::move(core)) {}

  [[nodiscard]] bool trained() const noexcept { return core_.trained(); }
  [[nodiscard]] std::int64_t seen_samples() const noexcept { return core_.seen_samples(); }

  OnlineLinearRegressor& learn_(const LabeledBatch& batch, const TrainOptions& options = {}) {
    place_ = detail::train_place(options);
    resolve(core_.learn(detail::placed(batch, place_), detail::placed(options, place_)), "online.learn");
    return *this;
  }

  OnlineLinearRegressor& learn_(const pluss::table::DataFrame& x,
                                const Series& y,
                                const TrainOptions& options = {}) {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.learn_(x,y)");
    const LabeledBatch batch = labeled_from_xy_(x, y, names, "online.learn_(x,y)");
    feature_names_ = names;
    return learn_(batch, options);
  }

  OnlineLinearRegressor& learn_(const pluss::table::DataFrame& x,
                                const pluss::table::Shelf& y,
                                const TrainOptions& options = {}) {
    return learn_(x, as_stratify_series(y), options);
  }

  OnlineLinearRegressor& advance_(const LabeledBatch& batch, const TrainOptions& options = {}) {
    const detail::Place place = detail::train_place(options);
    PLUSS_CHECK(!core_.trained() || place == place_,
                "pluss::ai::lymph: advance_() continues where the model learned. Give it the same .platform and "
                ".precision as learn_().");
    place_ = place;
    resolve(core_.advance(detail::placed(batch, place_), detail::placed(options, place_)), "online.advance");
    return *this;
  }

  OnlineLinearRegressor& advance_(const pluss::table::DataFrame& x,
                                  const Series& y,
                                  const TrainOptions& options = {}) {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.advance_(x,y)");
    const LabeledBatch batch = labeled_from_xy_(x, y, names, "online.advance_(x,y)");
    feature_names_ = names;
    return advance_(batch, options);
  }

  OnlineLinearRegressor& advance_(const pluss::table::DataFrame& x,
                                  const pluss::table::Shelf& y,
                                  const TrainOptions& options = {}) {
    return advance_(x, as_stratify_series(y), options);
  }

  [[nodiscard]] Series infer(const FeatureBatch& batch, const InferOptions& options = {}) const {
    return resolve(core_.infer(detail::placed(batch, fitted_place_(options)), options), "online.infer");
  }

  [[nodiscard]] Series infer(const pluss::table::DataFrame& x,
                             const InferOptions& options = {}) const {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.infer(x)");
    const FeatureBatch batch = feature_from_x_(x, names, "online.infer(x)");
    return infer(batch, options);
  }

  [[nodiscard]] Series assess_series(const LabeledBatch& batch, const AssessOptions& options = {}) const {
    const detail::Place place = fitted_place_(options);
    return resolve(core_.assess(detail::placed(batch, place), detail::placed(options, place)), "online.assess");
  }

  [[nodiscard]] Series assess_series(const pluss::table::DataFrame& x,
                                     const Series& y,
                                     const AssessOptions& options = {}) const {
    const auto names = !feature_names_.empty() ? feature_names_ : default_series_feature_names_(x, "online.assess_series(x,y)");
    const LabeledBatch batch = labeled_from_xy_(x, y, names, "online.assess_series(x,y)");
    return assess_series(batch, options);
  }

  [[nodiscard]] Series assess_series(const pluss::table::DataFrame& x,
                                     const pluss::table::Shelf& y,
                                     const AssessOptions& options = {}) const {
    return assess_series(x, as_stratify_series(y), options);
  }

  [[nodiscard]] MetricReport assess(const LabeledBatch& batch, const AssessOptions& options = {}) const {
    return metric_report_from_series_(assess_series(batch, options), default_assess_metrics_(TaskKind::Regression, options));
  }

  [[nodiscard]] MetricReport assess(const pluss::table::DataFrame& x,
                                    const Series& y,
                                    const AssessOptions& options = {}) const {
    return metric_report_from_series_(assess_series(x, y, options), default_assess_metrics_(TaskKind::Regression, options));
  }

  [[nodiscard]] MetricReport assess(const pluss::table::DataFrame& x,
                                    const pluss::table::Shelf& y,
                                    const AssessOptions& options = {}) const {
    return metric_report_from_series_(assess_series(x, y, options), default_assess_metrics_(TaskKind::Regression, options));
  }

  [[nodiscard]] const ::pluss::ai::nodej::online::OnlineLinearRegressor& core() const noexcept { return core_; }
  [[nodiscard]] ::pluss::ai::nodej::online::OnlineLinearRegressor& core() noexcept { return core_; }

private:
  // An online model stays where it learned.
  template <class Options>
  [[nodiscard]] detail::Place fitted_place_(const Options& options) const {
    const detail::Place place = detail::call_place(options, place_);
    PLUSS_CHECK(place == place_, "pluss::ai::lymph: an online model infers and assesses where it learned.");
    return place;
  }

  detail::Place place_{};
  [[nodiscard]] static DataFrameBatchOptions default_data_options_(pluss::msharp::RangeView::Of<std::string> feature_names) {
    DataFrameBatchOptions options{};
    options.feature_names = copy_range_values(feature_names);
    options.layout = ObservationLayout::Rows;
    options.shelf_policy = DataShelfPolicy::CastTemporalToSeries;
    options.note_policy = DataNotePolicy::Reject;
    return options;
  }

  [[nodiscard]] static std::vector<std::string> default_series_feature_names_(const pluss::table::DataFrame& frame,
                                                                               const char* where) {
    const auto names = frame.feataxis().series().features();
    if (names.empty()) {
      ::pluss::throw_error(std::string(where) + ": input DataFrame has no Series features.");
    }
    return names;
  }

  [[nodiscard]] static FeatureBatch feature_from_x_(const pluss::table::DataFrame& x,
                                                    pluss::msharp::RangeView::Of<std::string> names,
                                                    const char* where) {
    return resolve(feature_batch_from_dataframe(x, default_data_options_(names)), std::string(where) + ".feature_batch_from_dataframe");
  }

  [[nodiscard]] static LabeledBatch labeled_from_xy_(const pluss::table::DataFrame& x,
                                                     const Series& y,
                                                     pluss::msharp::RangeView::Of<std::string> names,
                                                     const char* where) {
    const FeatureBatch x_batch = feature_from_x_(x, names, where);
    LabeledBatch batch{
        .features = x_batch,
        .y = y.to(x_batch.x.platform(), ScalarType::Float64).reshape({x_batch.sample_count()}),
        .sample_weights = pluss::series::undefined(),
    };
    resolve(validate_labeled(batch), std::string(where) + ".validate_labeled");
    return batch;
  }

  ::pluss::ai::nodej::online::OnlineLinearRegressor core_{};
  std::vector<std::string> feature_names_{};
};

[[nodiscard]] inline OnlineLinearClassifier linear_classifier() {
  return OnlineLinearClassifier();
}

[[nodiscard]] inline OnlineLinearClassifier linear_classifier(OnlineLinearOptions options) {
  return OnlineLinearClassifier(options);
}

[[nodiscard]] inline OnlineLinearRegressor linear_regressor(OnlineLinearOptions options = {}) {
  return OnlineLinearRegressor(options);
}

} // namespace pluss::ai::lymph::models::online

namespace pluss::ai::lymph::models {
using OnlineLinearClassifier = online::OnlineLinearClassifier;
using OnlineLinearRegressor = online::OnlineLinearRegressor;

[[nodiscard]] inline OnlineLinearClassifier linear_classifier() {
  return online::linear_classifier();
}

[[nodiscard]] inline OnlineLinearClassifier linear_classifier(OnlineLinearOptions options) {
  return online::linear_classifier(options);
}

[[nodiscard]] inline OnlineLinearRegressor linear_regressor(OnlineLinearOptions options = {}) {
  return online::linear_regressor(options);
}
} // namespace pluss::ai::lymph::models

#pragma once

// Where Lymph computes and in what type. NodeJ computes wherever its data is; Lymph has defaults of its own (the CPU,
// Float64) that learn(), infer() and assess() can override through their options, and moves the data itself.

#include "pluss/ai/compute.h"
#include "pluss/ai/nodej/dataset.h"
#include "pluss/ai/nodej/options.h"
#include "pluss/detail/result_read.h"

#include <optional>

namespace pluss::ai::lymph {

using ::pluss::ai::TrainPlatform;

// The numbers of a small result (a metric per metric, an importance per feature) as host doubles, wherever it lives. A
// GPU held to no copy-back lets such a read through; data-sized arrays are not read this way.
[[nodiscard]] inline std::vector<double> small_values(const Series& result) {
  const ::pluss::detail::ResultRead reading;
  return result.to(pluss::pCPU, ScalarType::Float64).reshape({result.numel()}).host<double>().array().data;
}

// NodeJ's options plus where and in what type to train. Each conversion below names every member of its NodeJ struct,
// so a member added there stops this header compiling until it is added here too.
struct TrainOptions {
  using Classic = ::pluss::ai::nodej::TrainOptions;

  ::pluss::ai::nodej::ObservationLayout layout = Classic{}.layout;
  ::pluss::ai::nodej::MissingPolicy missing = Classic{}.missing;
  ::pluss::ai::nodej::UnknownCategoryPolicy unknown_categorical = Classic{}.unknown_categorical;
  std::int64_t max_iterations = Classic{}.max_iterations;
  double tolerance = Classic{}.tolerance;
  bool warm_start = Classic{}.warm_start;
  bool track_diagnostics = Classic{}.track_diagnostics;
  ::pluss::ai::nodej::RandomState random{};
  Series sample_weights = pluss::series::undefined();
  ::pluss::ai::nodej::ClassWeightMode class_weight = Classic{}.class_weight;
  // For ClassWeightMode::Custom use [negative_class_weight, positive_class_weight].
  Series class_weights = pluss::series::undefined();
  ::pluss::ai::nodej::ScoreCalibration calibration = Classic{}.calibration;
  std::int64_t calibration_iterations = Classic{}.calibration_iterations;
  double calibration_tolerance = Classic{}.calibration_tolerance;
  Series parameter_lower_bounds = pluss::series::undefined();
  Series parameter_upper_bounds = pluss::series::undefined();
  ::pluss::ai::nodej::BalanceTarget balance{};
  TrainPlatform platform = TrainPlatform::CPU;
  ScalarType precision = ScalarType::Float64;

  [[nodiscard]] operator Classic() const {
    Classic out;
    auto& [a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q] = out;
    a = layout, b = missing, c = unknown_categorical, d = max_iterations, e = tolerance, f = warm_start;
    g = track_diagnostics, h = random, i = sample_weights, j = class_weight, k = class_weights, l = calibration;
    m = calibration_iterations, n = calibration_tolerance, o = parameter_lower_bounds, p = parameter_upper_bounds;
    q = balance;
    return out;
  }
};

// Left unset, platform and precision are the ones the model learned with.
struct InferOptions {
  using Classic = ::pluss::ai::nodej::InferOptions;

  ::pluss::ai::nodej::ObservationLayout layout = Classic{}.layout;
  ::pluss::ai::nodej::MissingPolicy missing = Classic{}.missing;
  ::pluss::ai::nodej::UnknownCategoryPolicy unknown_categorical = Classic{}.unknown_categorical;
  // Binary decision threshold in probability space for classification.
  double positive_threshold = Classic{}.positive_threshold;
  std::optional<TrainPlatform> platform{};
  std::optional<ScalarType> precision{};

  [[nodiscard]] operator Classic() const {
    Classic out;
    auto& [a, b, c, d] = out;
    a = layout, b = missing, c = unknown_categorical, d = positive_threshold;
    return out;
  }
};

struct AssessOptions {
  using Classic = ::pluss::ai::nodej::AssessOptions;

  ::pluss::ai::nodej::ObservationLayout layout = Classic{}.layout;
  std::vector<::pluss::ai::nodej::MetricKind> metrics{};
  Series sample_weights = pluss::series::undefined();
  // Binary decision threshold in probability space for metrics that require hard labels.
  double positive_threshold = Classic{}.positive_threshold;
  // Quantile used when MetricKind::QuantileLoss is requested (0 < q < 1).
  double regression_quantile = Classic{}.regression_quantile;
  std::optional<TrainPlatform> platform{};
  std::optional<ScalarType> precision{};

  [[nodiscard]] operator Classic() const {
    Classic out;
    auto& [a, b, c, d, e] = out;
    a = layout, b = metrics, c = sample_weights, d = positive_threshold, e = regression_quantile;
    return out;
  }
};

namespace detail {

// A platform and a type that go together, checked.
struct Place {
  Platform platform = pluss::pCPU;
  ScalarType precision = ScalarType::Float64;

  [[nodiscard]] bool operator==(const Place& other) const {
    return platform == other.platform && precision == other.precision;
  }
};

[[nodiscard]] inline Place checked_place(Platform platform, ScalarType precision) {
  PLUSS_CHECK(precision == ScalarType::Float32 || precision == ScalarType::Float64,
              "pluss::ai::lymph: a model computes in Float32 or Float64; set .precision to one of them.");
  PLUSS_CHECK(platform != pluss::pMPS || precision != ScalarType::Float64,
              "pluss::ai::lymph: MPS does not support Float64, Lymph's default precision. Set .precision = "
              "pluss::ScalarType::Float32 in the options, or stay on the CPU.");
  return {platform, precision};
}

[[nodiscard]] inline Place train_place(const TrainOptions& options) {
  return checked_place(::pluss::ai::resolve_platform(options.platform), options.precision);
}

// Where one infer() or assess() call runs: the model's place, but for what the options name.
template <class Options>
[[nodiscard]] Place call_place(const Options& options, const Place& fitted) {
  return checked_place(options.platform ? ::pluss::ai::resolve_platform(*options.platform) : fitted.platform,
                       options.precision.value_or(fitted.precision));
}

// Features take the precision, whatever they were.
[[nodiscard]] inline Series placed_features(const Series& x, const Place& place) {
  return x.defined() ? x.to(place.platform, place.precision) : x;
}

// Labels, weights and the like keep a whole-number type and only move.
[[nodiscard]] inline Series placed_values(const Series& v, const Place& place) {
  if (!v.defined()) return v;
  const ScalarType t = v.scalar_type();
  const bool floating = t == ScalarType::Float16 || t == ScalarType::BFloat16 || t == ScalarType::Float32 ||
      t == ScalarType::Float64;
  return floating ? v.to(place.platform, place.precision) : v.to(place.platform);
}

[[nodiscard]] inline ::pluss::ai::nodej::FeatureBatch placed(const ::pluss::ai::nodej::FeatureBatch& batch,
                                                             const Place& place) {
  return {placed_features(batch.x, place), batch.layout};
}

[[nodiscard]] inline ::pluss::ai::nodej::LabeledBatch placed(const ::pluss::ai::nodej::LabeledBatch& batch,
                                                             const Place& place) {
  return {placed(batch.features, place), placed_values(batch.y, place), placed_values(batch.sample_weights, place)};
}

[[nodiscard]] inline ::pluss::ai::nodej::TrainOptions placed(const TrainOptions& options, const Place& place) {
  ::pluss::ai::nodej::TrainOptions out = options;
  out.sample_weights = placed_values(out.sample_weights, place);
  out.class_weights = placed_values(out.class_weights, place);
  out.parameter_lower_bounds = placed_values(out.parameter_lower_bounds, place);
  out.parameter_upper_bounds = placed_values(out.parameter_upper_bounds, place);
  return out;
}

[[nodiscard]] inline ::pluss::ai::nodej::AssessOptions placed(const AssessOptions& options, const Place& place) {
  ::pluss::ai::nodej::AssessOptions out = options;
  out.sample_weights = placed_values(out.sample_weights, place);
  return out;
}

// For calls that train and score in one go: scoring happens where training did.
inline void require_one_place(const AssessOptions& assess, const char* who) {
  PLUSS_CHECK(!assess.platform && !assess.precision,
              std::string(who) + ": this call trains and scores in one place. Set .platform and .precision on the "
                                 "TrainOptions, not on the AssessOptions.");
}

}  // namespace detail
}  // namespace pluss::ai::lymph

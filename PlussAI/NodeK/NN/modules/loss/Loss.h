#pragma once

#include <pluss/nn_detail.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace pluss::ai::nn {

enum class LossReduction {
  None,
  Mean,
  Sum,
};

namespace losses {

struct MSEOptions {
  LossReduction reduction{LossReduction::Mean};
};

struct RelativeMSEOptions {
  LossReduction reduction{LossReduction::Mean};
  double epsilon{1e-12};
  bool use_absolute_divisor{true};
};

struct HuberOptions {
  double delta{1.0};
  LossReduction reduction{LossReduction::Mean};
};

struct L1Options {
  LossReduction reduction{LossReduction::Mean};
};

struct SmoothL1Options {
  double beta{1.0};
  LossReduction reduction{LossReduction::Mean};
};

struct BCEWithLogitsOptions {
  LossReduction reduction{LossReduction::Mean};
  Series weight = pluss::series::undefined();
  Series positive_class_weight = pluss::series::undefined();
};

struct NLLOptions {
  LossReduction reduction{LossReduction::Mean};
  std::int64_t class_dim{-1};
  Series class_weight = pluss::series::undefined();
  bool use_ignore_index{false};
  std::int64_t ignore_index{-100};
};

struct CrossEntropyOptions {
  LossReduction reduction{LossReduction::Mean};
  std::int64_t class_dim{-1};
  double label_smoothing{0.0};
  Series class_weight = pluss::series::undefined();
  bool use_ignore_index{false};
  std::int64_t ignore_index{-100};
};

struct SigmoidFocalOptions {
  double alpha{0.25};  // the weight of the positives against the negatives; below 0: none
  double gamma{2.0};   // how strongly the easy examples are turned down
  LossReduction reduction{LossReduction::Mean};
};

struct DiceOptions {
  double smooth{1.0};  // added above and below, so that a class absent from both sides scores 1
};

struct CTCOptions {
  std::int64_t blank{0};  // the class that stands for "nothing here"
  LossReduction reduction{LossReduction::Mean};  // Mean: each loss over its target length, then averaged
  bool zero_infinity{false};  // a target that cannot fit its input counts as 0 instead of infinity
};

namespace detail {

inline Series scalar_on_(double value, const Series& like) {
  return pluss::series::full({}, value, like.scalar_type()).to(like.platform());
}

inline bool same_shape_(const Series& a, const Series& b) {
  if (a.dim() != b.dim()) return false;
  for (std::int64_t i = 0; i < a.dim(); ++i) {
    if (a.sizes()[i] != b.sizes()[i]) return false;
  }
  return true;
}

inline void require_same_shape_(const Series& a, const Series& b, const char* what) {
  PLUSS_CHECK(same_shape_(a, b), std::string("pluss::") + what + ": expected matching shapes");
}

inline std::int64_t normalize_dim_(std::int64_t dim, std::int64_t rank, const char* what) {
  PLUSS_CHECK(rank > 0, std::string("pluss::") + what + ": expected rank > 0");
  std::int64_t out = dim;
  if (out < 0) out += rank;
  PLUSS_CHECK(out >= 0 && out < rank, std::string("pluss::") + what + ": class_dim out of range");
  return out;
}

inline void require_same_platform_(const Series& a, const Series& b, const char* what) {
  PLUSS_CHECK(a.platform() == b.platform(), std::string("pluss::") + what + ": platform mismatch");
}

inline Series reduce_loss_(const Series& per, LossReduction reduction, const char* what) {
  ::pluss::detail::nn::require_defined_(per, what);
  switch (reduction) {
    case LossReduction::None:
      return per;
    case LossReduction::Sum:
      return per.sum();
    case LossReduction::Mean:
    default:
      return per.mean();
  }
}

inline Series reduce_loss_with_denom_(const Series& per, LossReduction reduction, const Series& denom, const char* what) {
  ::pluss::detail::nn::require_defined_(per, what);
  ::pluss::detail::nn::require_defined_(denom, what);
  switch (reduction) {
    case LossReduction::None:
      return per;
    case LossReduction::Sum:
      return per.sum();
    case LossReduction::Mean:
    default: {
      const Series safe_denom = denom.clamp_min(1.0);
      return per.sum().div(safe_denom);
    }
  }
}

inline void require_class_weight_(const Series& class_weight,
                                  const Series& logits_like,
                                  std::int64_t class_dim,
                                  const char* what) {
  if (!class_weight.defined()) return;
  ::pluss::detail::nn::require_training_float_dtype_(class_weight.scalar_type(), what, "class_weight");
  PLUSS_CHECK(class_weight.dim() == 1, std::string("pluss::") + what + ": class_weight must be rank-1");
  PLUSS_CHECK(
      class_weight.sizes()[0] == logits_like.sizes()[class_dim],
      std::string("pluss::") + what + ": class_weight size must match class dimension");
  PLUSS_CHECK(
      class_weight.platform() == logits_like.platform(),
      std::string("pluss::") + what + ": class_weight platform mismatch");
}

inline Series class_weight_cast_(const Series& class_weight, const Series& like) {
  if (!class_weight.defined()) return class_weight;
  if (class_weight.scalar_type() == like.scalar_type()) return class_weight;
  return class_weight.to(like.scalar_type());
}

inline Series class_weight_for_index_target_(const Series& class_weight,
                                             const Series& safe_target_index,
                                             const Series& like) {
  if (!class_weight.defined()) {
    return pluss::series::ones(safe_target_index.sizes(), Config{}.with_dtype(like.scalar_type()).with_platform(like.platform()));
  }
  const Series flat = safe_target_index.reshape({safe_target_index.numel()});
  const Series gathered = class_weight.gather(0, flat);
  return gathered.reshape(safe_target_index.sizes()).to(like.scalar_type());
}

inline Series class_weight_view_(const Series& class_weight, const Series& logits_like, std::int64_t class_dim) {
  std::vector<std::int64_t> weight_shape(static_cast<std::size_t>(logits_like.dim()), 1);
  weight_shape[static_cast<std::size_t>(class_dim)] = logits_like.sizes()[class_dim];
  return class_weight.reshape(weight_shape);
}


inline void require_target_matches_logits_except_class_(const Series& target,
                                                        const Series& logits,
                                                        std::int64_t class_dim,
                                                        const char* what) {
  PLUSS_CHECK(
      target.dim() + 1 == logits.dim(),
      std::string("pluss::") + what + ": index target rank must be logits rank - 1");
  for (std::int64_t li = 0, ti = 0; li < logits.dim(); ++li) {
    if (li == class_dim) continue;
    PLUSS_CHECK(
        logits.sizes()[li] == target.sizes()[ti],
        std::string("pluss::") + what + ": index target shape mismatch with logits");
    ++ti;
  }
}

} // namespace detail

inline Series MSE(const Series& prediction, const Series& target, const MSEOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(prediction, "nn::losses::MSE");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::MSE");
  ::pluss::detail::nn::require_training_float_dtype_(prediction.scalar_type(), "nn::losses::MSE", "prediction");
  ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::MSE", "target");
  detail::require_same_platform_(prediction, target, "nn::losses::MSE");
  const Series per = prediction.add(target.neg()).square();
  return detail::reduce_loss_(per, options.reduction, "nn::losses::MSE");
}

inline Series RelativeMSE(const Series& prediction,
                          const Series& target,
                          const Series& divisor,
                          const RelativeMSEOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(prediction, "nn::losses::RelativeMSE");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::RelativeMSE");
  ::pluss::detail::nn::require_defined_(divisor, "nn::losses::RelativeMSE");
  ::pluss::detail::nn::require_training_float_dtype_(prediction.scalar_type(), "nn::losses::RelativeMSE", "prediction");
  ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::RelativeMSE", "target");
  ::pluss::detail::nn::require_training_float_dtype_(divisor.scalar_type(), "nn::losses::RelativeMSE", "divisor");
  detail::require_same_platform_(prediction, target, "nn::losses::RelativeMSE");
  detail::require_same_platform_(prediction, divisor, "nn::losses::RelativeMSE");
  PLUSS_CHECK(
      options.epsilon > 0.0 && std::isfinite(options.epsilon),
      "pluss::nn::losses::RelativeMSE: epsilon must be positive and finite");

  Series denom = (divisor.scalar_type() == prediction.scalar_type()) ? divisor : divisor.to(prediction.scalar_type());
  if (options.use_absolute_divisor) denom = denom.abs();
  denom = denom.clamp_min(options.epsilon);

  const Series per = prediction.add(target.neg()).square().div(denom);
  return detail::reduce_loss_(per, options.reduction, "nn::losses::RelativeMSE");
}

inline Series Huber(const Series& prediction, const Series& target, const HuberOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(prediction, "nn::losses::Huber");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::Huber");
  ::pluss::detail::nn::require_training_float_dtype_(prediction.scalar_type(), "nn::losses::Huber", "prediction");
  ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::Huber", "target");
  detail::require_same_platform_(prediction, target, "nn::losses::Huber");
  PLUSS_CHECK(
      options.delta > 0.0 && std::isfinite(options.delta),
      "pluss::nn::losses::Huber: delta must be positive and finite");

  const Series err = prediction.add(target.neg());
  const Series abs_err = err.abs();
  const Series quadratic = abs_err.clamp(0.0, options.delta);
  const Series linear = abs_err.sub(quadratic);
  const Series per = quadratic.square().mul(0.5).add(linear.mul(options.delta));
  return detail::reduce_loss_(per, options.reduction, "nn::losses::Huber");
}

inline Series L1(const Series& prediction, const Series& target, const L1Options& options = {}) {
  ::pluss::detail::nn::require_defined_(prediction, "nn::losses::L1");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::L1");
  ::pluss::detail::nn::require_training_float_dtype_(prediction.scalar_type(), "nn::losses::L1", "prediction");
  ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::L1", "target");
  detail::require_same_platform_(prediction, target, "nn::losses::L1");
  const Series per = prediction.sub(target).abs();
  return detail::reduce_loss_(per, options.reduction, "nn::losses::L1");
}

inline Series SmoothL1(const Series& prediction, const Series& target, const SmoothL1Options& options = {}) {
  ::pluss::detail::nn::require_defined_(prediction, "nn::losses::SmoothL1");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::SmoothL1");
  ::pluss::detail::nn::require_training_float_dtype_(prediction.scalar_type(), "nn::losses::SmoothL1", "prediction");
  ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::SmoothL1", "target");
  detail::require_same_platform_(prediction, target, "nn::losses::SmoothL1");
  PLUSS_CHECK(
      options.beta >= 0.0 && std::isfinite(options.beta),
      "pluss::nn::losses::SmoothL1: beta must be finite and non-negative");
  if (options.beta == 0.0) {
    return L1(prediction, target, L1Options{.reduction = options.reduction});
  }
  const Series err = prediction.sub(target);
  const Series abs_err = err.abs();
  const Series quadratic = err.square().mul(0.5 / options.beta);
  const Series linear = abs_err.sub(0.5 * options.beta);
  const Series per = pluss::series::where(abs_err.lt(options.beta), quadratic, linear);
  return detail::reduce_loss_(per, options.reduction, "nn::losses::SmoothL1");
}

inline Series BCEWithLogits(const Series& logits, const Series& target, const BCEWithLogitsOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(logits, "nn::losses::BCEWithLogits");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::BCEWithLogits");
  ::pluss::detail::nn::require_training_float_dtype_(logits.scalar_type(), "nn::losses::BCEWithLogits", "logits");
  ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::BCEWithLogits", "target");
  detail::require_same_platform_(logits, target, "nn::losses::BCEWithLogits");
  detail::require_same_shape_(logits, target, "nn::losses::BCEWithLogits");

  const Series tgt = (target.scalar_type() == logits.scalar_type()) ? target : target.to(logits.scalar_type());
  const Series base = logits.neg().softplus();
  const Series one = detail::scalar_on_(1.0, logits);

  Series log_weight = one;
  if (options.positive_class_weight.defined()) {
    detail::require_same_platform_(options.positive_class_weight, logits, "nn::losses::BCEWithLogits");
    ::pluss::detail::nn::require_training_float_dtype_(
        options.positive_class_weight.scalar_type(), "nn::losses::BCEWithLogits", "positive_class_weight");
    const Series pos_w = (options.positive_class_weight.scalar_type() == logits.scalar_type())
                             ? options.positive_class_weight
                             : options.positive_class_weight.to(logits.scalar_type());
    log_weight = pos_w.sub(one).mul(tgt).add(one);
  }

  Series per = logits.mul(one.sub(tgt)).add(log_weight.mul(base));
  if (options.weight.defined()) {
    detail::require_same_platform_(options.weight, logits, "nn::losses::BCEWithLogits");
    ::pluss::detail::nn::require_training_float_dtype_(options.weight.scalar_type(), "nn::losses::BCEWithLogits", "weight");
    const Series w = (options.weight.scalar_type() == logits.scalar_type())
                         ? options.weight
                         : options.weight.to(logits.scalar_type());
    per = per.mul(w);
  }
  return detail::reduce_loss_(per, options.reduction, "nn::losses::BCEWithLogits");
}

inline Series NLL(const Series& log_probs, const Series& target, const NLLOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(log_probs, "nn::losses::NLL");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::NLL");
  ::pluss::detail::nn::require_training_float_dtype_(log_probs.scalar_type(), "nn::losses::NLL", "input");
  detail::require_same_platform_(log_probs, target, "nn::losses::NLL");
  PLUSS_CHECK(
      target.scalar_type() == ScalarType::Int32 || target.scalar_type() == ScalarType::Int64,
      "pluss::nn::losses::NLL: target must contain Int32/Int64 class indices");

  const std::int64_t class_dim = detail::normalize_dim_(options.class_dim, log_probs.dim(), "nn::losses::NLL");
  detail::require_target_matches_logits_except_class_(target, log_probs, class_dim, "nn::losses::NLL");
  detail::require_class_weight_(options.class_weight, log_probs, class_dim, "nn::losses::NLL");

  const Series target_i64 = target.to(ScalarType::Int64);
  Series active_mask = pluss::series::undefined();
  Series safe_target = target_i64;
  if (options.use_ignore_index) {
    active_mask = target_i64.ne(options.ignore_index);
    safe_target = pluss::series::where(active_mask, target_i64, pluss::series::zeros_like(target_i64, ScalarType::Int64));
  }

  const Series gather_index = safe_target.unsqueeze(class_dim);
  Series per = log_probs.gather(class_dim, gather_index).squeeze(class_dim).neg();

  const Series class_weight = detail::class_weight_cast_(options.class_weight, log_probs);
  Series class_scale = detail::class_weight_for_index_target_(class_weight, safe_target, log_probs);
  per = per.mul(class_scale);

  Series denom = pluss::series::undefined();
  if (options.class_weight.defined()) {
    denom = class_scale.sum();
  } else {
    denom = detail::scalar_on_(static_cast<double>(target.numel()), per);
  }
  if (options.use_ignore_index) {
    per = pluss::series::where(active_mask, per, pluss::series::zeros_like(per, per.scalar_type()));
    const Series active_f = active_mask.to(per.scalar_type());
    if (options.class_weight.defined()) {
      denom = class_scale.mul(active_f).sum();
    } else {
      denom = active_f.sum();
    }
  }

  return detail::reduce_loss_with_denom_(per, options.reduction, denom, "nn::losses::NLL");
}

inline Series CrossEntropy(const Series& logits, const Series& target, const CrossEntropyOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(logits, "nn::losses::CrossEntropy");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::CrossEntropy");
  ::pluss::detail::nn::require_training_float_dtype_(logits.scalar_type(), "nn::losses::CrossEntropy", "logits");
  detail::require_same_platform_(logits, target, "nn::losses::CrossEntropy");
  PLUSS_CHECK(
      options.label_smoothing >= 0.0 && options.label_smoothing <= 1.0 && std::isfinite(options.label_smoothing),
      "pluss::nn::losses::CrossEntropy: label_smoothing must be finite in [0,1]");

  const std::int64_t class_dim = detail::normalize_dim_(options.class_dim, logits.dim(), "nn::losses::CrossEntropy");
  detail::require_class_weight_(options.class_weight, logits, class_dim, "nn::losses::CrossEntropy");
  const Series log_probs = logits.log_softmax(class_dim);

  const bool target_is_prob = pluss::codem::dtype_of(target.scalar_type()).is_floating();
  if (target_is_prob) {
    ::pluss::detail::nn::require_training_float_dtype_(target.scalar_type(), "nn::losses::CrossEntropy", "target");
    PLUSS_CHECK(
        !options.use_ignore_index,
        "pluss::nn::losses::CrossEntropy: ignore_index is only valid for class-index targets");
    detail::require_same_shape_(target, logits, "nn::losses::CrossEntropy");
    Series probs = (target.scalar_type() == logits.scalar_type()) ? target : target.to(logits.scalar_type());
    if (options.label_smoothing > 0.0) {
      const double inv_classes = 1.0 / static_cast<double>(logits.sizes()[class_dim]);
      probs = probs.mul(1.0 - options.label_smoothing).add(options.label_smoothing * inv_classes);
    }
    if (options.class_weight.defined()) {
      const Series w = detail::class_weight_cast_(options.class_weight, logits);
      probs = probs.mul(detail::class_weight_view_(w, logits, class_dim));
    }
    const Series per = probs.mul(log_probs).sum(class_dim).neg();
    return detail::reduce_loss_(per, options.reduction, "nn::losses::CrossEntropy");
  }

  PLUSS_CHECK(
      target.scalar_type() == ScalarType::Int32 || target.scalar_type() == ScalarType::Int64,
      "pluss::nn::losses::CrossEntropy: target must be Int32/Int64 class indices or training-float probabilities");

  if (options.label_smoothing == 0.0) {
    return NLL(
        log_probs,
        target,
        NLLOptions{
            .reduction = options.reduction,
            .class_dim = class_dim,
            .class_weight = options.class_weight,
            .use_ignore_index = options.use_ignore_index,
            .ignore_index = options.ignore_index,
        });
  }

  detail::require_target_matches_logits_except_class_(target, logits, class_dim, "nn::losses::CrossEntropy");
  const Series target_i64 = target.to(ScalarType::Int64);
  Series active_mask = pluss::series::undefined();
  Series safe_target = target_i64;
  if (options.use_ignore_index) {
    active_mask = target_i64.ne(options.ignore_index);
    safe_target = pluss::series::where(active_mask, target_i64, pluss::series::zeros_like(target_i64, ScalarType::Int64));
  }

  const Series gather_index = safe_target.unsqueeze(class_dim);
  Series nll_per = log_probs.gather(class_dim, gather_index).squeeze(class_dim).neg();

  const Series class_weight = detail::class_weight_cast_(options.class_weight, logits);
  Series class_scale = detail::class_weight_for_index_target_(class_weight, safe_target, log_probs);
  nll_per = nll_per.mul(class_scale);

  Series smooth_per = pluss::series::undefined();
  if (class_weight.defined()) {
    // The weighted sum of every class's log-probability over the number of classes: the weights are not normalised.
    const double inv_classes = 1.0 / static_cast<double>(logits.sizes()[class_dim]);
    smooth_per = log_probs.mul(detail::class_weight_view_(class_weight, logits, class_dim)).sum(class_dim).neg().mul(inv_classes);
  } else {
    smooth_per = log_probs.mean(class_dim).neg();
  }

  Series per = nll_per.mul(1.0 - options.label_smoothing).add(smooth_per.mul(options.label_smoothing));
  Series denom = options.class_weight.defined()
                     ? class_scale.sum()
                     : detail::scalar_on_(static_cast<double>(target.numel()), per);

  if (options.use_ignore_index) {
    per = pluss::series::where(active_mask, per, pluss::series::zeros_like(per, per.scalar_type()));
    const Series active_f = active_mask.to(per.scalar_type());
    if (options.class_weight.defined()) {
      denom = class_scale.mul(active_f).sum();
    } else {
      denom = active_f.sum();
    }
  }

  return detail::reduce_loss_with_denom_(per, options.reduction, denom, "nn::losses::CrossEntropy");
}

// Sigmoid focal loss: binary cross entropy in which examples already predicted well count for little. For
// detectors, where almost every place is background. `target` holds 0s and 1s in the shape of `logits`.
inline Series SigmoidFocal(const Series& logits, const Series& target, const SigmoidFocalOptions& options = {}) {
  PLUSS_CHECK(options.gamma >= 0.0 && options.alpha <= 1.0,
              "pluss::nn::losses::SigmoidFocal: gamma must not be negative, and alpha at most 1");
  const Series per = BCEWithLogits(logits, target, {.reduction = LossReduction::None});
  const Series wanted = (target.scalar_type() == logits.scalar_type()) ? target : target.to(logits.scalar_type());
  const Series probability = logits.sigmoid();
  const Series right = probability.mul(wanted).add(probability.neg().add(1.0).mul(wanted.neg().add(1.0)));
  Series out = per.mul(right.neg().add(1.0).pow(options.gamma));
  if (options.alpha >= 0.0) out = out.mul(wanted.mul(2.0 * options.alpha - 1.0).add(1.0 - options.alpha));
  return detail::reduce_loss_(out, options.reduction, "nn::losses::SigmoidFocal");
}

// One minus the Dice coefficient (twice the shared area over the two areas together), averaged over the classes: for
// segmentation, where a small object would vanish in a mean over pixels. `logits` is [N, classes, ...]. With one class
// `target` holds 0s and 1s, in the shape of `logits` or without its class dimension; with more it holds each element's
// class number [N, ...].
inline Series Dice(const Series& logits, const Series& target, const DiceOptions& options = {}) {
  ::pluss::detail::nn::require_defined_(logits, "nn::losses::Dice");
  ::pluss::detail::nn::require_defined_(target, "nn::losses::Dice");
  ::pluss::detail::nn::require_training_float_dtype_(logits.scalar_type(), "nn::losses::Dice", "logits");
  detail::require_same_platform_(logits, target, "nn::losses::Dice");
  PLUSS_CHECK(logits.dim() >= 2, "pluss::nn::losses::Dice: logits are [N, classes, ...]");
  const std::int64_t classes = logits.size(1);
  const bool binary = classes == 1;
  const Series truth = target.dim() == logits.dim() ? target.squeeze(1) : target;
  const Series probability = binary ? logits.sigmoid() : logits.softmax(1);
  PLUSS_CHECK(truth.dim() == logits.dim() - 1 && truth.numel() * classes == logits.numel(),
              "pluss::nn::losses::Dice: target has one value for each element of a class plane");

  Series total = detail::scalar_on_(0.0, logits);
  for (std::int64_t c = 0; c < classes; ++c) {
    const Series wanted = (binary ? truth : truth.eq(c)).to(logits.scalar_type());
    const Series predicted = probability.select(1, c);
    const Series shared = predicted.mul(wanted).sum();
    const Series areas = predicted.sum().add(wanted.sum());
    total = total.add(shared.mul(2.0).add(options.smooth).div(areas.add(options.smooth)));
  }
  return total.div(static_cast<double>(classes)).neg().add(1.0);
}

namespace detail {

// Stands for log(0) in the CTC recursion. Finite, so that sensitivities through log-add stay finite.
inline constexpr double kCtcImpossible = -1e30;

}  // namespace detail

// Connectionist temporal classification (Graves et al., 2006): how unlikely a label sequence is
// under any alignment of it to the frames. `log_probs` is [frames, N, classes] (apply log_softmax first), `targets`
// [N, longest] holds class numbers (never the blank), and the lengths [N] say how much of each row counts.
inline Series CTC(const Series& log_probs, const Series& targets, const Series& input_lengths,
                  const Series& target_lengths, const CTCOptions& options = {}) {
  constexpr const char* what = "nn::losses::CTC";
  ::pluss::detail::nn::require_defined_(log_probs, what);
  ::pluss::detail::nn::require_defined_(targets, what);
  ::pluss::detail::nn::require_training_float_dtype_(log_probs.scalar_type(), what, "log_probs");
  detail::require_same_platform_(log_probs, targets, what);
  PLUSS_CHECK(log_probs.dim() == 3 && targets.dim() == 2 && targets.size(0) == log_probs.size(1),
              "pluss::nn::losses::CTC: log_probs is [frames, N, classes] and targets [N, longest]");
  const std::int64_t frames = log_probs.size(0), rows = log_probs.size(1), classes = log_probs.size(2);
  const std::int64_t longest = targets.size(1), states = 2 * longest + 1;
  PLUSS_CHECK(options.blank >= 0 && options.blank < classes, "pluss::nn::losses::CTC: blank is not a class");
  PLUSS_CHECK(input_lengths.dim() == 1 && input_lengths.size(0) == rows && target_lengths.dim() == 1 &&
                  target_lengths.size(0) == rows,
              "pluss::nn::losses::CTC: one input length and one target length per row");

  const auto platform = log_probs.platform();
  const ScalarType given = log_probs.scalar_type();
  const ScalarType type = given == ScalarType::Float64 ? given : ScalarType::Float32;
  const Config reals = Config{}.with_dtype(type).with_platform(platform);
  const Config wholes = Config{}.with_dtype(ScalarType::Int64).with_platform(platform);
  const Series scores = log_probs.to(type);
  const Series heard = input_lengths.to(ScalarType::Int64).to(platform);
  const Series wanted = target_lengths.to(ScalarType::Int64).to(platform);

  // the states are blank, first label, blank, second label, ..., blank; padding becomes blank
  const Series blank = pluss::series::full({rows, 1}, options.blank, wholes);
  Series path = blank;
  if (longest > 0) {
    const Series used = pluss::series::arange(0, longest, wholes).unsqueeze(0).lt(wanted.unsqueeze(1));
    const Series labels = pluss::series::where(used, targets.to(ScalarType::Int64),
                                               pluss::series::full({rows, longest}, options.blank, wholes));
    const Series pairs = blank.expand({rows, longest}).unsqueeze(2).unite({labels.unsqueeze(2)}, 2, true);
    path = pairs.reshape({rows, 2 * longest}).unite({blank}, 1, true);
  }
  const Series emit = scores.gather(2, path.unsqueeze(0).expand({frames, rows, states}));

  const Series impossible = pluss::series::full({rows, states}, detail::kCtcImpossible, reals);
  // alpha moved `by` states along the path
  const auto moved = [&](const Series& alpha, std::int64_t by) {
    if (by >= states) return impossible;
    return impossible.slice(1, 0, by).unite({alpha.slice(1, 0, states - by)}, 1, true);
  };
  // a path may jump over the blank between two different labels
  Series may_skip = path.ne(options.blank);
  if (states > 2) {
    const Series differs = path.slice(1, 2, states).ne(path.slice(1, 0, states - 2));
    may_skip = may_skip.slice(1, 0, 2).logical_and(may_skip.slice(1, 0, 2).logical_not()).unite(
        {may_skip.slice(1, 2, states).logical_and(differs)}, 1, true);
  }

  const Series state = pluss::series::arange(0, states, wholes).unsqueeze(0);
  Series alpha = pluss::series::where(state.lt(2), emit.select(0, 0), impossible);
  for (std::int64_t t = 1; t < frames; ++t) {
    const Series arrive = alpha.logaddexp(moved(alpha, 1))
                              .logaddexp(pluss::series::where(may_skip, moved(alpha, 2), impossible));
    alpha = pluss::series::where(heard.unsqueeze(1).gt(t), arrive + emit.select(0, t), alpha);
  }

  // a path ends on the last label or on the blank after it
  const Series last = (wanted * 2).unsqueeze(1);
  const Series zero = pluss::series::zeros_like(last);
  const Series before = pluss::series::where(last.gt(0), last - 1, zero);
  const Series ending = alpha.gather(1, last)
                            .logaddexp(pluss::series::where(last.gt(0), alpha.gather(1, before),
                                                            impossible.slice(1, 0, 1)))
                            .squeeze(1);
  Series loss = ending.neg();
  const double lost = options.zero_infinity ? 0.0 : std::numeric_limits<double>::infinity();
  loss = pluss::series::where(ending.gt(detail::kCtcImpossible / 2), loss,
                              pluss::series::full({rows}, lost, reals));
  switch (options.reduction) {
    case LossReduction::None:
      return loss.to(given);
    case LossReduction::Sum:
      return loss.sum().to(given);
    case LossReduction::Mean:
    default:
      return (loss / wanted.clamp_min(1).to(type)).mean().to(given);
  }
}

} // namespace losses

} // namespace pluss::ai::nn

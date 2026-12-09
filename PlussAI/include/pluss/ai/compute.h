#pragma once

// Where PlussAI computes and in what type, and the one place that refuses or warns about it, so that every part of the
// library behaves and speaks the same way.

#include "pluss/nn.h"

#include <cmath>
#include <limits>
#include <string>
#include <string_view>

namespace pluss::ai {

// Enum, not a bool: "use a GPU if there is one" and "I want a GPU, tell me if you can't" deserve different answers
// when there is none (a warning against an error).
enum class TrainPlatform : std::uint8_t {
  CPU = 0,   // always the CPU, the default, so that using a GPU is something the caller asks for
  GPU = 1,   // a GPU is required: CUDA if available, else MPS, else pluss::Error
  Auto = 2,  // CUDA if available, else MPS, else a warning and the CPU
};

// `requested` against what this machine really has.
[[nodiscard]] inline Platform resolve_platform(TrainPlatform requested) {
  if (requested == TrainPlatform::CPU) return pluss::pCPU;
  if (pluss::cuda::is_ready()) return pluss::pCUDA;
  if (pluss::mps::is_ready()) return pluss::pMPS;
  PLUSS_CHECK(requested != TrainPlatform::GPU,
              "pluss::ai: TrainPlatform::GPU was asked for, but there is no usable GPU: neither CUDA nor MPS is "
              "available to this build of PlussII on this machine. Use TrainPlatform::CPU to train on the CPU, or "
              "TrainPlatform::Auto to use a GPU only when there is one.");
  pluss::validate::warn("pluss::ai: TrainPlatform::Auto found no usable GPU (CUDA or MPS); training on the CPU.");
  return pluss::pCPU;
}

// The floating type a model computes in, decided by its features: float32 and float64 stay as they are. The half types
// compute in float32, which the solvers need and in which sums do not overflow. Whole numbers and booleans take the
// widest float their platform has.
[[nodiscard]] inline ScalarType compute_type(const Series& features) {
  switch (features.scalar_type()) {
    case ScalarType::Float32:
    case ScalarType::Float64: return features.scalar_type();
    case ScalarType::Float16:
    case ScalarType::BFloat16: return ScalarType::Float32;
    default: return features.platform() == pluss::pMPS ? ScalarType::Float32 : ScalarType::Float64;
  }
}

// The type results come back in: the caller's own float type, or the computing type for whole-number features.
[[nodiscard]] inline ScalarType result_type(ScalarType given, ScalarType computed) {
  return given == ScalarType::Float16 || given == ScalarType::BFloat16 ? given : computed;
}

// The spacing of numbers around 1 in a computing type.
[[nodiscard]] inline double epsilon_of(ScalarType type) {
  return type == ScalarType::Float64 ? std::numeric_limits<double>::epsilon()
                                     : static_cast<double>(std::numeric_limits<float>::epsilon());
}

namespace detail {

[[nodiscard]] inline std::string platform_text(Platform platform) {
  return platform == pluss::pCUDA ? "CUDA" : platform == pluss::pMPS ? "MPS" : "the CPU";
}

[[nodiscard]] inline std::string platform_code(Platform platform) {
  return platform == pluss::pCUDA ? "pluss::pCUDA" : platform == pluss::pMPS ? "pluss::pMPS" : "pluss::pCPU";
}

// The lower levels never move or convert what they are given. These say why two Series cannot work together and what
// the caller can do about it; an empty answer means they can.

// Moving what a model learned, whose `state` is one of those Series.
[[nodiscard]] inline std::string move_problem(const Series& state, Platform platform, ScalarType type) {
  if (platform != pluss::pMPS || type != ScalarType::Float64 || !state.defined()) return {};
  return "pluss::ai: this model holds float64, which MPS does not support. Convert it first "
         "(model.to(pluss::ScalarType::Float32)), or keep it on the CPU.";
}

// New data against a fitted model, whose `state` is one of the Series it learned.
[[nodiscard]] inline std::string model_mismatch(const Series& state, const Series& features, std::string_view who) {
  const std::string name(who);
  if (state.platform() != features.platform()) {
    return name + ": the model was fitted on " + platform_text(state.platform()) + " but this data is on " +
           platform_text(features.platform()) + ". Bring one to the other: x.to(" + platform_code(state.platform()) + ") moves the data, model.to(" +
           platform_code(features.platform()) + ") moves the model.";
  }
  const ScalarType needed = compute_type(features);
  if (state.scalar_type() == needed) return {};
  const bool wide = state.scalar_type() == ScalarType::Float64;
  return name + ": the model was fitted in " + std::string(pluss::codem::dtype_of(state.scalar_type()).name) +
         " but this data computes in " + std::string(pluss::codem::dtype_of(needed).name) +
         ". Convert one to the other: x.to(pluss::ScalarType::" + (wide ? "Float64" : "Float32") +
         ") converts the data, model.to(pluss::ScalarType::" + (wide ? "Float32" : "Float64") + ") converts the model.";
}

[[nodiscard]] inline std::string label_mismatch(const Series& features, const Series& labels, std::string_view who) {
  if (features.platform() == labels.platform()) return {};
  return std::string(who) + ": the labels are on " + platform_text(labels.platform()) + " but the features are on " +
         platform_text(features.platform()) + ". Put both on one platform first (y.to(" +
         platform_code(features.platform()) + ")).";
}

// `what` names the thing that has the dtype: "the data", "execution.precision", ...
inline void require_dtype_on(Platform platform, ScalarType dtype, std::string_view what) {
  PLUSS_CHECK(platform != pluss::pMPS || (dtype != ScalarType::Float64 && dtype != ScalarType::Complex128),
              "pluss::ai: " + std::string(what) + " is " + (dtype == ScalarType::Float64 ? "Float64" : "Complex128") +
                  ", which MPS does not support. Reduce it to Float32 (x.to(pluss::ScalarType::Float32)), or train on "
                  "the CPU (TrainPlatform::CPU) or on CUDA.");
}

// `x` moved to `platform`; an undefined Series stays as it is.
[[nodiscard]] inline Series on_platform(const Series& x, Platform platform, std::string_view what = "the data") {
  if (!x.defined()) return x;
  require_dtype_on(platform, x.scalar_type(), what);
  return x.to(platform);
}

// A solve keeps about -log10(condition * epsilon) correct digits; below this many the caller is told.
inline constexpr double kTrustedDigits = 2.0;

// `condition` is the condition number of what is being solved, or a lower bound of it.
inline void warn_if_ill_conditioned(double condition, ScalarType type, std::string_view who) {
  if (condition * epsilon_of(type) <= std::pow(10.0, -kTrustedDigits)) return;
  pluss::validate::warn(std::string(who) + ": these features are badly conditioned for " +
                        std::string(pluss::codem::dtype_of(type).name) +
                        ", so the result may be inaccurate. " +
                        (type == ScalarType::Float64 ? "Scale them, or add regularization."
                                                     : "Use float64 features, scale them, or add regularization."));
}

}  // namespace detail
}  // namespace pluss::ai

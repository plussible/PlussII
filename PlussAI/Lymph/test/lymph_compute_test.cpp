// Lymph's platform and precision options: the defaults, what learn() remembers, what one infer() or assess() may
// override, and what raises.

#include <pluss/ai/lymph/api.h>
#include <pluss/pluss.h>

#include <iostream>
#include <string>

namespace lymph = pluss::ai::lymph;
using pluss::ScalarType;
using pluss::Series;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

template <class Call>
static void raises(Call call, const std::string& part, const std::string& what) {
  try {
    call();
    check(false, what + ": nothing was raised");
  } catch (const pluss::Error& e) {
    check(std::string(e.message()).find(part) != std::string::npos, what + ": " + std::string(e.message()));
  }
}

static double gap(const Series& a, const Series& b) {
  return (a.to(pluss::pCPU).to(ScalarType::Float64) - b.to(pluss::pCPU).to(ScalarType::Float64)).abs().max().item<double>();
}

int main() {
  const Series x = pluss::series::randn({80, 3}, ScalarType::Float32, 1);
  const Series y = x.select(1, 0) * 2.0 - x.select(1, 1) + 0.5;
  const lymph::LabeledBatch batch{{x}, y};
  const lymph::FeatureBatch features{x};

  auto model = lymph::models::linear::linear_regression().standard_scaler();
  model.learn_(batch);
  const Series wide = model.infer(features);
  check(wide.scalar_type() == ScalarType::Float64 && wide.platform() == pluss::pCPU,
        "default learn() computes in Float64 on the CPU, whatever the data was");

  const Series narrow = model.infer(features, {.precision = ScalarType::Float32});
  check(narrow.scalar_type() == ScalarType::Float32, "infer() runs in the precision it is asked for");
  check(gap(wide, narrow) < 1e-4, "and predicts the same");
  check(model.infer(features).scalar_type() == ScalarType::Float64, "and leaves the model as it was");

  auto small = lymph::models::linear::linear_regression().standard_scaler();
  small.learn_(batch, {.precision = ScalarType::Float32});
  check(small.infer(features).scalar_type() == ScalarType::Float32, "infer() uses the precision learn() used");
  const auto copy = small.clone();
  check(copy.infer(features).scalar_type() == ScalarType::Float32, "a clone keeps it");
  const Series score = small.assess_series(batch);
  check(score.defined(), "assess() runs where the model learned");

  raises([&] { model.learn_(batch, {.precision = ScalarType::Int32}); }, "Float32 or Float64", "a whole-number precision");

  if (pluss::mps::is_ready()) {
    auto gpu = lymph::models::linear::linear_regression().standard_scaler();
    raises([&] { gpu.learn_(batch, {.platform = lymph::TrainPlatform::GPU}); }, "MPS does not support Float64",
           "the default precision on MPS");
    gpu.learn_(batch, {.platform = lymph::TrainPlatform::GPU, .precision = ScalarType::Float32});
    const Series out = gpu.infer(features);  // the data is on the CPU; Lymph brings it over
    check(out.platform() == pluss::pMPS, "a model that learned on the GPU infers there");
    check(gap(wide, out) < 1e-4, "and predicts the same there");
    const Series back = gpu.infer(features, {.platform = lymph::TrainPlatform::CPU});
    check(back.platform() == pluss::pCPU && gap(wide, back) < 1e-4, "one call can run on the CPU");
  }

  const double cv = lymph::metrics::detail::cross_validate_score(
      lymph::models::linear::linear_regression().model_spec().value(), batch, lymph::MetricKind::R2, {},
      {.precision = ScalarType::Float32});
  check(cv > 0.99, "cross-validation trains in the precision asked for");
  raises(
      [&] {
        (void)lymph::metrics::detail::cross_validate_score(
            lymph::models::linear::linear_regression().model_spec().value(), batch, lymph::MetricKind::R2, {}, {},
            {.precision = ScalarType::Float32});
      },
      "Set .platform and .precision on the TrainOptions", "knobs on the scoring options of a training call");

  std::cout << (failures == 0 ? "lymph compute options: all checks passed" : "lymph compute options: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const pluss::Series truth = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64);
  const pluss::Series pred = pluss::make_series({1.0, 3.0, 3.0, 6.0}, {4}, f64);

  const pluss::Series median =
      cls::regression_metrics(truth, pred, {cls::MetricKind::QuantileLoss}).value();
  std::cout << "QuantileLoss at 0.5 = " << median << "\n";

  const pluss::Series high =
      cls::regression_metrics(truth, pred, {cls::MetricKind::QuantileLoss}, 0.8).value();
  std::cout << "QuantileLoss at 0.8 = " << high << "\n";

  const auto bad = cls::regression_metrics(truth, pred, {cls::MetricKind::QuantileLoss}, 1.5);
  std::cout << "quantile 1.5: " << bad.status().message << "\n";

  return 0;
}

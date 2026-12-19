#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>

int main() {
  namespace lymph = pluss::ai::lymph;
  namespace regression = lymph::metrics::regression;
  using pluss::ScalarType;

  const pluss::Config f64 =
      pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);

  const pluss::Series truth = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64);
  const pluss::Series predicted = pluss::make_series({1.0, 3.0, 3.0, 6.0}, {4}, f64);

  const lymph::metrics::MetricReport median =
      regression::report(truth, predicted, {lymph::MetricKind::QuantileLoss});
  std::cout << "quantile loss at 0.5 = " << median.quantile_loss.item<double>() << "\n";

  const lymph::metrics::MetricReport high =
      regression::report(truth, predicted, {lymph::MetricKind::QuantileLoss}, 0.8);
  std::cout << "quantile loss at 0.8 = " << high.quantile_loss.item<double>() << "\n";

  try {
    (void)regression::report(truth, predicted, {lymph::MetricKind::QuantileLoss}, 1.5);
  } catch (const pluss::Error& e) {
    std::cout << "quantile 1.5: " << e.message() << "\n";
  }

  return 0;
}

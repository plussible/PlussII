// The forecast of an exactly evaluated ARMA fit is the exact predictor given the whole series: on a short series with a
// strong moving-average term the filter has not settled, and the forecast must still equal the best linear predictor
// computed from the process's full covariance matrix (reference values from numpy: gamma from arma_acovf, K = S21 S11^-1 y).
#include <pluss/ma.h>

#include <cmath>
#include <iostream>
#include <vector>

namespace ts = pluss::subsp::stats::ts;

int main() {
  const std::vector<double> y = {3.3810514076, 3.6325446592, 1.089819127, 1.4157364078, -0.1772001723, -1.425638089,
                                 -0.7110883423, -3.8665064398, -2.8809685294, 1.4905313768, 0.5152552175, -1.1486981694,
                                 0.1446176197, 0.4086049156, -0.7255016054, -3.6819070614, -3.2023033082, -0.4106033133,
                                 0.5542157299, -2.3093593284, -0.448371986, 2.8906745529, 0.9334278002, 3.866720438};
  const std::vector<double> want = {5.406739557, 2.703369778, 1.351684889, 0.675842445};
  const auto x = pluss::make_series(y, {static_cast<std::int64_t>(y.size())});
  ts::ArimaFit fit;
  fit.ar = {0.5};
  fit.ma = {0.85};
  fit.sigma = 2.0;
  const auto got = fit.forecast(4, x).items<double>();
  int failures = 0;
  for (std::size_t i = 0; i < want.size(); ++i)
    if (std::abs(got[i] - want[i]) > 1e-6) {
      ++failures;
      std::cout << "step " << i + 1 << ": " << got[i] << " vs " << want[i] << "\n";
    }
  if (failures) return 1;
  std::cout << "exact forecast matches the best linear predictor\n";
  return 0;
}

#include "04_deep_learning/data/matrix.h"

#include <cmath>

namespace dl::data {

using pluss::table::DataFrame;

Matrix to_matrix(const DataFrame& frame, const std::vector<std::string>& features, const std::string& label) {
  const std::int64_t n = frame.ncases(), k = static_cast<std::int64_t>(features.size());
  std::vector<double> flat(static_cast<std::size_t>(n * k));
  Matrix out;
  for (std::int64_t j = 0; j < k; ++j) {
    const auto col = frame.features(features[static_cast<std::size_t>(j)]).as_series().items<double>();
    double sum = 0.0, count = 0.0;
    for (double v : col) if (!std::isnan(v)) { sum += v; count += 1.0; }
    const double mean = sum / count;
    double var = 0.0;
    for (double v : col) if (!std::isnan(v)) var += (v - mean) * (v - mean);
    const double sd = std::sqrt(var / (count - 1.0));
    out.mean.push_back(mean);
    out.scale.push_back(sd);
    for (std::int64_t i = 0; i < n; ++i) {
      const double v = col[static_cast<std::size_t>(i)];
      flat[static_cast<std::size_t>(i * k + j)] = ((std::isnan(v) ? mean : v) - mean) / sd;
    }
  }
  std::vector<double> target = frame.features(label).as_series().items<double>();
  for (double& v : target) v /= 1e5;
  const auto f32 = pluss::ScalarType::Float32;
  out.x = pluss::make_series(flat, {n, k}).to(f32);
  out.y = pluss::make_series(target, {n, 1}).to(f32);
  return out;
}

}  // namespace dl::data

// PSNR and SSIM, written with Series operations so that they run wherever the pictures are and can be differentiated.

#include <pluss/ai/insight/metrics.h>

#include <pluss/ai/conv.h>
#include <pluss/exception.h>

#include "CodeM/core/Series.h"

#include <cmath>
#include <string>
#include <vector>

namespace pluss::ai::insight {
namespace {

using ::pluss::ScalarType;
using ::pluss::Series;

void check_pair(const Series& pictures, const Series& truth, double peak, const char* what) {
  const std::string name = std::string("insight::") + what + ": ";
  PLUSS_CHECK(pictures.defined() && truth.defined() && (pictures.dim() == 3 || pictures.dim() == 4),
              name + "expected pictures [channels, height, width] or [N, channels, height, width]");
  PLUSS_CHECK(std::vector<std::int64_t>(pictures.sizes().begin(), pictures.sizes().end()) ==
                  std::vector<std::int64_t>(truth.sizes().begin(), truth.sizes().end()),
              name + "the pictures and the truth differ in size");
  PLUSS_CHECK(pictures.scalar_type() == truth.scalar_type() &&
                  (pictures.scalar_type() == ScalarType::Float32 || pictures.scalar_type() == ScalarType::Float64),
              name + "both must be Float32 or both Float64");
  PLUSS_CHECK(peak > 0, name + "peak must be positive");
}

// The mean of each picture: over its channels, height and width.
Series per_picture(const Series& values) { return values.mean(-1).mean(-1).mean(-1); }

}  // namespace

Series psnr(const Series& pictures, const Series& truth, double peak) {
  check_pair(pictures, truth, peak, "psnr");
  const Series error = per_picture((pictures - truth).square());
  return error.log().mul(-10.0 / std::log(10.0)).add(20.0 * std::log10(peak));
}

Series ssim(const Series& pictures, const Series& truth, const SsimOptions& options) {
  check_pair(pictures, truth, options.peak, "ssim");
  const std::int64_t window = options.window;
  PLUSS_CHECK(window >= 1 && options.sigma > 0, "insight::ssim: the window and sigma must be positive");
  PLUSS_CHECK(pictures.size(-1) >= window && pictures.size(-2) >= window,
              "insight::ssim: the pictures are smaller than the window");

  std::vector<double> weights(static_cast<std::size_t>(window));
  double total = 0.0;
  for (std::int64_t i = 0; i < window; ++i) {
    const double from_middle = static_cast<double>(i) - static_cast<double>(window - 1) / 2.0;
    weights[i] = std::exp(-from_middle * from_middle / (2.0 * options.sigma * options.sigma));
    total += weights[i];
  }
  for (double& weight : weights) weight /= total;
  const Series line = ::pluss::make_series(weights, {window}).to(pictures.scalar_type()).to(pictures.platform());
  const Series down = line.reshape({1, 1, window, 1});
  const Series across = line.reshape({1, 1, 1, window});

  // Channels are filtered one at a time, as separate one-channel pictures; the window is applied down and then across.
  const std::int64_t planes = pictures.numel() / (pictures.size(-1) * pictures.size(-2));
  const std::vector<std::int64_t> flat{planes, 1, pictures.size(-2), pictures.size(-1)};
  const Series x = pictures.reshape(flat);
  const Series y = truth.reshape(flat);
  const auto local_mean = [&](const Series& values) {
    return ::pluss::ai::conv2d(::pluss::ai::conv2d(values, down), across);
  };

  const Series mean_x = local_mean(x);
  const Series mean_y = local_mean(y);
  const Series var_x = local_mean(x.square()) - mean_x.square();
  const Series var_y = local_mean(y.square()) - mean_y.square();
  const Series together = local_mean(x * y) - mean_x * mean_y;
  const double c1 = std::pow(options.k1 * options.peak, 2);
  const double c2 = std::pow(options.k2 * options.peak, 2);
  const Series map = (mean_x * mean_y * 2.0 + c1) * (together * 2.0 + c2) /
                     ((mean_x.square() + mean_y.square() + c1) * (var_x + var_y + c2));

  std::vector<std::int64_t> back(pictures.sizes().begin(), pictures.sizes().end() - 2);
  back.push_back(map.size(-2));
  back.push_back(map.size(-1));
  return per_picture(map.reshape(back));
}

}  // namespace pluss::ai::insight

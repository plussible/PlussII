#pragma once

// Scoring pictures a model made (PSNR, SSIM) and scoring a detector (mean average precision, as COCO defines it).

#include <pluss/ai/insight/ops.h>

#include <cstdint>
#include <vector>

namespace pluss::ai::insight {

// Both compare pictures with the true ones: [channels, height, width] gives one number, [N, channels, height, width]
// one for each picture. Values are Float32 or Float64 running from 0 to `peak`. Both are differentiable, so
// 1 - ssim(out, truth).mean() can be trained on.

// Peak signal to noise ratio in decibels, 10 log10(peak^2 / mean squared error). Equal pictures give infinity.
::pluss::Series psnr(const ::pluss::Series& pictures, const ::pluss::Series& truth, double peak = 1.0);

struct SsimOptions {
  double peak = 1.0;
  std::int64_t window = 11;  // pixels across, of a Gaussian window
  double sigma = 1.5;
  double k1 = 0.01;  // steadies the ratio of the means
  double k2 = 0.03;  // and that of the variances
};

// Structural similarity (Wang et al. 2004): 1 for equal pictures. The window stays inside the picture, which must be at
// least as large as it, and the result is averaged over its positions and the channels.
::pluss::Series ssim(const ::pluss::Series& pictures, const ::pluss::Series& truth, const SsimOptions& options = {});

// Add every picture's found and true objects, then compute(). A found box counts as right when it has the true box's
// class and overlaps it by at least the threshold, each true box once, best scores first; at most 100 found boxes per
// picture and class are looked at. Precision is read at 101 recall points. The scoring runs on the CPU.
class DetectionMetric {
public:
  struct Result {
    double map = 0.0;    // averaged over overlap thresholds 0.5, 0.55, ... 0.95
    double map50 = 0.0;  // at 0.5 alone
    double map75 = 0.0;  // at 0.75 alone
    // map of each class number up to the largest seen; -1 for a class with no true object.
    std::vector<double> per_class;
  };

  void add(const ops::Objects& found, const ops::Objects& truth);
  [[nodiscard]] Result compute() const;

private:
  struct Picture {
    std::vector<float> found, truth;  // boxes, four numbers each
    std::vector<float> scores;
    std::vector<std::int64_t> found_labels, truth_labels;
  };
  std::vector<Picture> pictures_;
};

}  // namespace pluss::ai::insight

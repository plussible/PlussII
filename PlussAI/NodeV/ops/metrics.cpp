// COCO's average precision, following pycocotools' evaluate and accumulate (without its crowd and area-size splits).

#include <pluss/ai/insight/metrics.h>

#include <pluss/exception.h>

#include "CodeM/core/Series.h"

#include <algorithm>
#include <array>
#include <numeric>

namespace pluss::ai::insight {
namespace {

using ::pluss::ScalarType;
using ::pluss::Series;

constexpr int kThresholds = 10;          // 0.50 to 0.95 in steps of 0.05
constexpr int kRecallPoints = 101;       // 0.00 to 1.00
constexpr std::size_t kMostPerPicture = 100;

std::vector<float> flat(const Series& values) {
  return values.to(::pluss::pCPU).to(ScalarType::Float32).contiguous().reshape({-1}).items<float>();
}

std::vector<std::int64_t> whole(const Series& values) {
  return values.to(::pluss::pCPU).to(ScalarType::Int64).contiguous().reshape({-1}).items<std::int64_t>();
}

double iou_of(const float* a, const float* b) {
  const double wide = std::max(0.0f, std::min(a[2], b[2]) - std::max(a[0], b[0]));
  const double high = std::max(0.0f, std::min(a[3], b[3]) - std::max(a[1], b[1]));
  const double both = wide * high;
  const double either = static_cast<double>(a[2] - a[0]) * (a[3] - a[1]) +
                        static_cast<double>(b[2] - b[0]) * (b[3] - b[1]) - both;
  return either > 0 ? both / either : 0.0;
}

}  // namespace

void DetectionMetric::add(const ops::Objects& found, const ops::Objects& truth) {
  PLUSS_CHECK(found.boxes.defined() && found.labels.defined() && found.scores.defined() && truth.boxes.defined() &&
                  truth.labels.defined(),
              "insight::DetectionMetric::add: found objects need boxes, labels and scores; true ones boxes and labels");
  Picture picture{flat(found.boxes), flat(truth.boxes), flat(found.scores), whole(found.labels), whole(truth.labels)};
  PLUSS_CHECK(picture.found.size() == 4 * picture.scores.size() &&
                  picture.found_labels.size() == picture.scores.size() &&
                  picture.truth.size() == 4 * picture.truth_labels.size(),
              "insight::DetectionMetric::add: boxes, labels and scores differ in number");
  pictures_.push_back(std::move(picture));
}

DetectionMetric::Result DetectionMetric::compute() const {
  std::int64_t classes = 0;
  for (const Picture& p : pictures_) {
    for (const std::int64_t c : p.truth_labels) classes = std::max(classes, c + 1);
    for (const std::int64_t c : p.found_labels) classes = std::max(classes, c + 1);
  }

  Result out;
  out.per_class.assign(static_cast<std::size_t>(classes), -1.0);
  int scored = 0;
  for (std::int64_t label = 0; label < classes; ++label) {
    struct Hit {
      float score;
      std::array<bool, kThresholds> right;
    };
    std::vector<Hit> hits;
    std::size_t real = 0;
    for (const Picture& p : pictures_) {
      std::vector<std::size_t> truth;
      for (std::size_t i = 0; i < p.truth_labels.size(); ++i) {
        if (p.truth_labels[i] == label) truth.push_back(i);
      }
      real += truth.size();
      std::vector<std::size_t> mine;
      for (std::size_t i = 0; i < p.found_labels.size(); ++i) {
        if (p.found_labels[i] == label) mine.push_back(i);
      }
      std::stable_sort(mine.begin(), mine.end(),
                       [&](std::size_t a, std::size_t b) { return p.scores[a] > p.scores[b]; });
      if (mine.size() > kMostPerPicture) mine.resize(kMostPerPicture);

      const std::size_t first = hits.size();
      for (const std::size_t i : mine) hits.push_back({p.scores[i], {}});
      for (int t = 0; t < kThresholds; ++t) {
        const double threshold = 0.5 + 0.05 * t;
        std::vector<char> taken(truth.size(), 0);
        for (std::size_t d = 0; d < mine.size(); ++d) {
          double best = std::min(threshold, 1.0 - 1e-10);
          std::size_t match = truth.size();
          for (std::size_t g = 0; g < truth.size(); ++g) {
            if (taken[g]) continue;
            const double overlap = iou_of(&p.found[4 * mine[d]], &p.truth[4 * truth[g]]);
            if (overlap < best) continue;
            best = overlap;
            match = g;
          }
          if (match == truth.size()) continue;
          taken[match] = 1;
          hits[first + d].right[t] = true;
        }
      }
    }
    if (real == 0) continue;

    std::stable_sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.score > b.score; });
    std::array<double, kThresholds> average{};
    for (int t = 0; t < kThresholds; ++t) {
      std::vector<double> recall, precision;
      std::size_t right = 0;
      for (std::size_t i = 0; i < hits.size(); ++i) {
        right += hits[i].right[t] ? 1 : 0;
        recall.push_back(static_cast<double>(right) / static_cast<double>(real));
        precision.push_back(static_cast<double>(right) / static_cast<double>(i + 1));
      }
      // Precision at a recall is the best precision reached at that recall or a higher one.
      for (std::size_t i = precision.size(); i-- > 1;) precision[i - 1] = std::max(precision[i - 1], precision[i]);
      double sum = 0;
      for (int point = 0; point < kRecallPoints; ++point) {
        const double wanted = point / static_cast<double>(kRecallPoints - 1);
        const auto at = std::lower_bound(recall.begin(), recall.end(), wanted);
        if (at != recall.end()) sum += precision[static_cast<std::size_t>(at - recall.begin())];
      }
      average[t] = sum / kRecallPoints;
    }
    const double mean = std::accumulate(average.begin(), average.end(), 0.0) / kThresholds;
    out.per_class[static_cast<std::size_t>(label)] = mean;
    out.map += mean;
    out.map50 += average[0];
    out.map75 += average[5];
    ++scored;
  }
  if (scored > 0) {
    out.map /= scored;
    out.map50 /= scored;
    out.map75 /= scored;
  }
  return out;
}

}  // namespace pluss::ai::insight

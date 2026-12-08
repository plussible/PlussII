// Non-maximum suppression. On the CPU it is the usual loop over the boxes in score order. On a GPU the same result is
// computed with whole-array steps: a block of boxes at a time, each block settled by repeating "kept unless a kept,
// better box overlaps it" until nothing changes, which ends at exactly the loop's answer.

#include <pluss/ai/vision/ops.h>

#include <pluss/exception.h>

#include "CodeM/core/Series.h"

#include <algorithm>
#include <numeric>
#include <string>
#include <vector>

namespace pluss::ai::vision::ops {
namespace {

using ::pluss::ScalarType;
using ::pluss::Series;

// Boxes settled together on a GPU: the block's overlaps are a block x block array.
constexpr std::int64_t kGpuBlock = 2048;
// Up to this many boxes batched_nms shifts the groups apart and suppresses once; beyond it, shifting costs precision and
// the groups are taken one at a time. torchvision's bound on the CPU, used on every device so that they agree.
constexpr std::int64_t kMostShifted = 1000;

void check(const Series& boxes, const Series& scores, const char* op) {
  PLUSS_CHECK(boxes.defined() && boxes.dim() == 2 && boxes.size(1) == 4,
              std::string("vision::ops::") + op + ": expected boxes shaped [N, 4]");
  PLUSS_CHECK(scores.defined() && scores.dim() == 1 && scores.size(0) == boxes.size(0),
              std::string("vision::ops::") + op + ": expected one score per box");
}

Series positions(const std::vector<std::int64_t>& values) {
  Series out = ::pluss::codem::factory::empty({static_cast<std::int64_t>(values.size())}, ScalarType::Int64);
  std::copy(values.begin(), values.end(), reinterpret_cast<std::int64_t*>(out.raw_data()));
  return out;
}

Series nms_on_host(const Series& boxes, const Series& scores, double threshold) {
  const std::vector<float> box = boxes.to(ScalarType::Float32).contiguous().reshape({-1}).items<float>();
  const std::vector<float> score = scores.to(ScalarType::Float32).contiguous().items<float>();
  std::vector<std::int64_t> order(score.size());
  std::iota(order.begin(), order.end(), std::int64_t{0});
  std::stable_sort(order.begin(), order.end(), [&](std::int64_t a, std::int64_t b) { return score[a] > score[b]; });

  std::vector<float> area(score.size());
  for (std::size_t i = 0; i < score.size(); ++i) {
    area[i] = (box[4 * i + 2] - box[4 * i]) * (box[4 * i + 3] - box[4 * i + 1]);
  }
  std::vector<char> dropped(score.size(), 0);
  std::vector<std::int64_t> kept;
  for (std::size_t first = 0; first < order.size(); ++first) {
    const std::int64_t i = order[first];
    if (dropped[i]) continue;
    kept.push_back(i);
    for (std::size_t next = first + 1; next < order.size(); ++next) {
      const std::int64_t j = order[next];
      if (dropped[j]) continue;
      const float wide = std::max(0.0f, std::min(box[4 * i + 2], box[4 * j + 2]) - std::max(box[4 * i], box[4 * j]));
      const float high =
          std::max(0.0f, std::min(box[4 * i + 3], box[4 * j + 3]) - std::max(box[4 * i + 1], box[4 * j + 1]));
      const float both = wide * high;
      if (both / (area[i] + area[j] - both) > threshold) dropped[j] = 1;
    }
  }
  return positions(kept);
}

// For each column of a boolean [rows, columns] array: is any entry set?
Series any_row(const Series& pairs) { return pairs.to(ScalarType::Float32).amax(0).gt(0.0); }

Series nms_on_device(const Series& boxes, const Series& scores, double threshold) {
  const Series order = scores.argsort(0, /*descending=*/true);
  const Series sorted = boxes.to(ScalarType::Float32).index_select(0, order);
  const std::int64_t count = sorted.size(0);
  Series kept_boxes;
  std::vector<Series> kept;
  for (std::int64_t start = 0; start < count; start += kGpuBlock) {
    const std::int64_t size = std::min(kGpuBlock, count - start);
    const Series block = sorted.slice(0, start, start + size);
    const Series at = ::pluss::series::arange(0, static_cast<double>(size), 1)
                          .to(ScalarType::Int64)
                          .to(boxes.platform());
    Series alive = at.ge(0);
    if (kept_boxes.defined()) {
      alive = any_row(box_iou(kept_boxes, block).gt(threshold)).logical_not();
    }
    // suppresses(j, i): box j is better than box i and overlaps it too much.
    const Series suppresses = box_iou(block, block)
                                  .gt(threshold)
                                  .logical_and(at.unsqueeze(1).lt(at.unsqueeze(0)))
                                  .logical_and(alive.unsqueeze(1));
    Series keep = alive;
    for (;;) {
      const Series next = alive.logical_and(any_row(suppresses.logical_and(keep.unsqueeze(1))).logical_not());
      const bool settled = next.eq(keep).to(ScalarType::Float32).amin().item<float>() > 0.0f;
      keep = next;
      if (settled) break;
    }
    const Series chosen = at.masked_select(keep) + start;
    if (chosen.numel() == 0) continue;
    const Series chosen_boxes = sorted.index_select(0, chosen);
    kept_boxes = kept_boxes.defined() ? kept_boxes.unite({chosen_boxes}, 0) : chosen_boxes;
    kept.push_back(order.index_select(0, chosen));
  }
  return kept.size() == 1 ? kept.front() : kept.front().unite(std::vector<Series>(kept.begin() + 1, kept.end()), 0);
}

}  // namespace

Series nms(const Series& boxes, const Series& scores, double iou_threshold) {
  check(boxes, scores, "nms");
  if (boxes.size(0) == 0) return positions({}).to(boxes.platform());
  if (boxes.platform() == ::pluss::pCPU) return nms_on_host(boxes, scores, iou_threshold);
  return nms_on_device(boxes, scores, iou_threshold);
}

Series batched_nms(const Series& boxes, const Series& scores, const Series& groups, double iou_threshold) {
  check(boxes, scores, "batched_nms");
  PLUSS_CHECK(groups.defined() && groups.dim() == 1 && groups.size(0) == boxes.size(0),
              "vision::ops::batched_nms: expected one group per box");
  if (boxes.size(0) == 0) return positions({}).to(boxes.platform());
  if (boxes.size(0) <= kMostShifted) {
    // Each group's boxes are moved far from the others', so that they never overlap.
    const Series values = boxes.to(ScalarType::Float32);
    const Series apart = values.amax() + 1.0;
    const Series shifted = values + (groups.to(ScalarType::Float32) * apart).unsqueeze(1);
    return nms(shifted, scores, iou_threshold);
  }
  const Series every = ::pluss::series::arange(0, static_cast<double>(boxes.size(0)), 1)
                           .to(ScalarType::Int64)
                           .to(boxes.platform());
  std::vector<std::int64_t> names = groups.to(::pluss::pCPU).to(ScalarType::Int64).contiguous().items<std::int64_t>();
  std::sort(names.begin(), names.end());
  names.erase(std::unique(names.begin(), names.end()), names.end());
  std::vector<Series> kept;
  for (const std::int64_t name : names) {
    const Series members = every.masked_select(groups.eq(name));
    kept.push_back(members.index_select(
        0, nms(boxes.index_select(0, members), scores.index_select(0, members), iou_threshold)));
  }
  const Series all =
      kept.size() == 1 ? kept.front() : kept.front().unite(std::vector<Series>(kept.begin() + 1, kept.end()), 0);
  return all.index_select(0, scores.index_select(0, all).argsort(0, /*descending=*/true));
}

}  // namespace pluss::ai::vision::ops

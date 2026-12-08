#pragma once

// Operations for finding objects, following torchvision.ops: box geometry, non-maximum suppression, anchors, the offsets
// a detector predicts, and telling apart the objects in a mask.
//
// Boxes are [N, 4] floating point values (x1, y1, x2, y2) in pixels, x to the right and y downwards, with x1 <= x2 and
// y1 <= y2. Everything runs where its inputs are, on the CPU or a GPU, and the box operations carry gradients.

#include <pluss/core.h>

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace pluss::ai::vision::ops {

// The objects of one picture: what is there, or what a detector found (then with a score each).
struct Objects {
  ::pluss::Series boxes;   // [N, 4]
  ::pluss::Series labels;  // [N] Int64 class numbers
  ::pluss::Series scores;  // [N], empty for what is really there
};

// The ways of writing a box: its corners, its top left corner and size, or its centre and size.
enum class BoxFormat { Xyxy, Xywh, Cxcywh };

::pluss::Series box_convert(const ::pluss::Series& boxes, BoxFormat from, BoxFormat to);
::pluss::Series box_area(const ::pluss::Series& boxes);

// How much two boxes overlap. Plain is intersection over union (0 to 1). The others also say something about boxes that
// do not touch (-1 to 1): Generalized by the empty part of the box enclosing both, Distance by how far apart their
// centres are, Complete by that and the difference of their shapes.
enum class Overlap { Plain, Generalized, Distance, Complete };

// Every box of `a` against every box of `b`: [N, M].
::pluss::Series box_iou(const ::pluss::Series& a, const ::pluss::Series& b, Overlap kind = Overlap::Plain);

// One minus the overlap of each predicted box with its own target, both [N, 4]: [N]. As torchvision's
// generalized_box_iou_loss, distance_box_iou_loss and complete_box_iou_loss.
::pluss::Series box_loss(const ::pluss::Series& predicted, const ::pluss::Series& target,
                         Overlap kind = Overlap::Complete);

// Boxes cut to an image of this size.
::pluss::Series clip_boxes(const ::pluss::Series& boxes, std::int64_t height, std::int64_t width);

// The positions (Int64) of the boxes whose width and height are both at least `min_size`.
::pluss::Series keep_large(const ::pluss::Series& boxes, double min_size);

// The smallest box around the set pixels of each mask [N, height, width]; zeros for an empty mask.
::pluss::Series mask_boxes(const ::pluss::Series& masks);

// Non-maximum suppression: the positions of the boxes kept, best score first. A box is dropped when it overlaps a kept
// box with a higher score by more than `iou_threshold`.
::pluss::Series nms(const ::pluss::Series& boxes, const ::pluss::Series& scores, double iou_threshold);

// nms in which only boxes of the same group (an Int64 per box, usually its class) suppress each other.
::pluss::Series batched_nms(const ::pluss::Series& boxes, const ::pluss::Series& scores, const ::pluss::Series& groups,
                            double iou_threshold);

// The points a one-stage detector predicts from: the centres of a rows x columns grid of cells `stride` pixels apart,
// [rows * columns, 2] as (x, y), row by row.
::pluss::Series grid_points(std::int64_t rows, std::int64_t columns, double stride,
                            ::pluss::Platform platform = ::pluss::pCPU);

// Anchor boxes on a grid, as torchvision's AnchorGenerator makes them: for each cell, a box per ratio (height over
// width) and size (the square root of its area). [rows * columns * ratios * sizes, 4].
::pluss::Series grid_anchors(std::int64_t rows, std::int64_t columns, double stride, const std::vector<double>& sizes,
                             const std::vector<double>& ratios, ::pluss::Platform platform = ::pluss::pCPU);

// The offsets (dx, dy, dw, dh) that turn each anchor into its box, and back, as in Faster R-CNN and RetinaNet.
// `weights` scales the four offsets.
::pluss::Series encode_boxes(const ::pluss::Series& boxes, const ::pluss::Series& anchors,
                             std::array<double, 4> weights = {1, 1, 1, 1});
::pluss::Series decode_boxes(const ::pluss::Series& offsets, const ::pluss::Series& anchors,
                             std::array<double, 4> weights = {1, 1, 1, 1});

// Which target each anchor is to learn. `overlaps` is box_iou(targets, anchors) [targets, anchors]. The result has one
// Int64 per anchor: the target's position when the overlap reaches `high`, -1 (background) below `low`, and -2 (neither,
// leave out of the loss) between. With `keep_best`, each target also takes the anchors that overlap it most.
::pluss::Series match_boxes(const ::pluss::Series& overlaps, double high = 0.5, double low = 0.4,
                            bool keep_best = true);

// Tells apart the objects of a mask [height, width]: every set of touching non-zero pixels gets a number, 1, 2, ... in
// the order met row by row, and the rest is 0. `diagonal` counts pixels touching at a corner. The result is Int64, as
// scipy.ndimage.label gives it. mask.eq(k) is then object k, and mask_boxes its box.
::pluss::Series connected_components(const ::pluss::Series& mask, bool diagonal = false);

}  // namespace pluss::ai::vision::ops

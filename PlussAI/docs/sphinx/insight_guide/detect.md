# Boxes, detections and scores

A detector gives, for each picture, boxes with a class and a score. This page draws boxes, removes repeats, builds the anchors and targets a detector is trained on, and scores a detector with the mean average precision.

## How it works

Boxes are `[N, 4]` with the corners `x1, y1, x2, y2` in pixels: x to the right, y down from the top left. Labels are `Int64` class numbers and scores say how sure the detector is. `pluss::ai::insight::ops` works on these. A detector produces many boxes per object, so `nms` keeps the best of each group by overlap (intersection over union). For training, `grid_anchors` puts boxes on a grid, `match_boxes` decides which anchor learns which true box from their overlaps, and `encode_boxes` and `decode_boxes` convert between boxes and the offsets a model predicts. `DetectionMetric` collects each picture's found and true objects and returns the mean average precision, read at overlap thresholds from 0.5 to 0.95.

## Worked tour

### Draw what was found

Draw four boxes and one named box on the picture.

<!-- example: NodeV/guide/detect_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

int main() {
  // Draw what the detector found.
  const auto image = scene();
  // What a detector reports for the picture: the red square found three times, and a patch of ground found once.
  const auto raw = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f,
                                        25.0f, 17.0f, 45.0f, 33.0f,
                                        22.0f, 14.0f, 42.0f, 30.0f,
                                         2.0f,  2.0f, 12.0f, 10.0f}).reshape({4, 4});
  const auto scores = pluss::make_series({0.95f, 0.90f, 0.60f, 0.40f});
  const auto plain = insight::draw::boxes(image, raw, {.color = {255, 255, 0}, .width = 1});
  const auto named = insight::draw::labelled_boxes(image, raw.slice(0, 0, 1), {"square"});
  insight::save("found.png", plain);
  const auto changed = [&](const pluss::Series& drawn) { return drawn.to(pluss::ScalarType::Int32).ne(image.to(pluss::ScalarType::Int32)).sum().item<std::int64_t>(); };
  std::cout << "pixels changed by 4 boxes " << changed(plain) << ", by 1 named box " << changed(named) << "\n";
}
```

Output

```text
pixels changed by 4 boxes 438, by 1 named box 1366
```
<!-- /example -->

`boxes` draws an outline inside each box; `labelled_boxes` adds a tag with the name above it.

### Remove repeats and tidy

Three boxes on one object become one.

<!-- example: NodeV/guide/detect_2.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // What a detector reports for the picture: the red square found three times, and a patch of ground found once.
  const auto raw = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f,
                                        25.0f, 17.0f, 45.0f, 33.0f,
                                        22.0f, 14.0f, 42.0f, 30.0f,
                                         2.0f,  2.0f, 12.0f, 10.0f}).reshape({4, 4});
  const auto scores = pluss::make_series({0.95f, 0.90f, 0.60f, 0.40f});
  // How much the boxes overlap each other: the first three are one object.
  const auto overlap = insight::ops::box_iou(raw, raw);
  std::cout << values(overlap.select(0, 0)) << "\n";

  // Keep the best box of each group: with 0.5 the three become one, the patch stays.
  std::cout << "kept " << values(insight::ops::nms(raw, scores, 0.5)) << "\n";

  // Clean what a detector may produce: cut to the picture, then drop boxes that are too small.
  const auto tidy = insight::ops::clip_boxes(raw, 48, 64);
  std::cout << "large enough " << values(insight::ops::keep_large(tidy, 11.0)) << "\n";
}
```

Output

```text
1 0.8028169 0.6494845 0
kept 0 3
large enough 0 1 2
```
<!-- /example -->

`box_iou` is 0.80 and 0.65 between the first box and the two others of the same object, and 0 for the patch. `nms` with a threshold of 0.5 keeps the best score of each group, and `keep_large` drops the patch because it is only 10 pixels wide.

### Anchors, matching and offsets

The training targets for a detector on a small grid.

<!-- example: NodeV/guide/detect_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Anchors on a 3 x 4 grid of cells 16 pixels apart, one size and one shape: a box around each cell's corner.
  const auto anchors = insight::ops::grid_anchors(3, 4, 16.0, {32.0}, {1.0});
  std::cout << shape(anchors) << "\n";

  // The true box is the red square. Which anchors learn it, and which are background?
  const auto truth = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f}).reshape({1, 4});
  const auto overlaps = insight::ops::box_iou(truth, anchors);
  const auto chosen = insight::ops::match_boxes(overlaps);
  std::cout << "matched " << values(chosen) << "\n";

  // A detector learns the offsets that turn an anchor into the box; decoding turns them back.
  const auto best = overlaps.flatten().argmax().item<std::int64_t>();
  const auto anchor = anchors.slice(0, best, best + 1);
  const auto offsets = insight::ops::encode_boxes(truth, anchor);
  std::cout << "anchor " << best << ": offsets " << values(offsets) << "\n";
  std::cout << "decoded " << values(insight::ops::decode_boxes(offsets, anchor)) << "\n";
}
```

Output

```text
[12, 4]
matched -1 -1 -1 -1 -1 -1 0 -1 -1 -1 0 -1
anchor 6: offsets 0.0625 0.25 -0.47000363 -0.6931472
decoded 24 16 44 32
```
<!-- /example -->

Two of the twelve anchors overlap the true box by at least half and are matched to it; the rest are background, `-1`. `encode_boxes` gives what the model must predict for the best anchor and `decode_boxes` turns that back into the box.

### Score a detector

A detector that is exact, and one that is three pixels off.

<!-- example: NodeV/guide/detect_4.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // A detector that finds the square exactly, and one that finds it a few pixels off, on two pictures each.
  const auto truth = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f}).reshape({1, 4});
  const auto label = pluss::make_series({1}).to(pluss::ScalarType::Int64);
  const insight::ops::Objects there{truth, label, {}};
  const auto shifted = pluss::make_series({27.0f, 19.0f, 47.0f, 35.0f}).reshape({1, 4});
  const auto score = pluss::make_series({0.9f});

  for (const bool exact : {true, false}) {
    insight::DetectionMetric metric;
    for (int picture = 0; picture < 2; ++picture) metric.add({exact ? truth : shifted, label, score}, there);
    const auto result = metric.compute();
    std::cout << (exact ? "exact   " : "shifted ") << "map " << result.map << ", map50 " << result.map50 << ", map75 " << result.map75 << "\n";
  }
}
```

Output

```text
exact   map 1, map50 1, map75 1
shifted map 0.1, map50 1, map75 0
```
<!-- /example -->

The exact one scores 1 at every threshold. The shifted one still overlaps by more than 0.5, so `map50` stays high, but the stricter thresholds count it wrong and `map` falls.

## Decisions

- **`nms` threshold:** lower removes more. 0.5 is usual; raise it when objects of one class really overlap, such as a crowd.
- **`nms` or `batched_nms`:** `batched_nms` whenever the classes differ.
- **Which overlap for a loss:** `Complete` (the default of `box_loss`) when boxes may not yet touch; `Plain` is flat there.

## Pitfalls

### Pitfalls

Three things that give a plausible but wrong answer.

<!-- example: NodeV/guide/detect_5.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  const auto label = pluss::make_series({1}).to(pluss::ScalarType::Int64);
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f}).reshape({2, 4});
  const auto scores = pluss::make_series({0.9f, 0.8f});

  // nms compares every pair of boxes, whatever their class: a cat next to a dog can remove the dog.
  std::cout << "nms keeps " << values(insight::ops::nms(boxes, scores, 0.5)) << "\n";
  const auto classes = pluss::make_series({0, 1}).to(pluss::ScalarType::Int64);
  std::cout << "batched_nms keeps " << values(insight::ops::batched_nms(boxes, scores, classes, 0.5)) << "\n";

  // Boxes of a mask are the first and last set pixel, so a box of one pixel is 3 2 3 2, not 3 2 4 3.
  const auto single = (pluss::series::arange(0, 48, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 6, 8}).eq(19.0));
  std::cout << "mask box " << values(insight::ops::mask_boxes(single)) << "\n";

  // The metric needs scores for what was found: without them it refuses.
  insight::DetectionMetric metric;
  try {
    metric.add({boxes, classes, {}}, {boxes, classes, {}});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
nms keeps 0
batched_nms keeps 0 1
mask box 3 2 3 2
insight::DetectionMetric::add: found objects need boxes, labels and scores; true ones boxes and labels
```
<!-- /example -->

`nms` across classes drops a neighbour of another class; a mask's box counts its last pixel as inside; and the metric needs scores for found objects.

## Where next

- [`boxes`](../api/insight/draw/boxes.md), [`labelled_boxes`](../api/insight/draw/labelled_boxes.md)
- [`box_iou`](../api/insight/ops/box_iou.md), [`nms`](../api/insight/ops/nms.md), [`batched_nms`](../api/insight/ops/batched_nms.md), [`clip_boxes`](../api/insight/ops/clip_boxes.md), [`keep_large`](../api/insight/ops/keep_large.md), [`mask_boxes`](../api/insight/ops/mask_boxes.md)
- [`grid_anchors`](../api/insight/ops/grid_anchors.md), [`match_boxes`](../api/insight/ops/match_boxes.md), [`encode_boxes`](../api/insight/ops/encode_boxes.md), [`decode_boxes`](../api/insight/ops/decode_boxes.md), [`Objects`](../api/insight/ops/Objects.md)
- [`DetectionMetric`](../api/insight/metrics/DetectionMetric.md)
- Back: [Varying training pictures](augment.md); next: [Datasets](data.md)

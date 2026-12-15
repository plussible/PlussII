<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::labelled_boxes`

Draws boxes with a name on each.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::labelled_boxes(
    const pluss::Series& image, const pluss::Series& boxes,
    const std::vector<std::string>& names,
    const pluss::ai::insight::draw::Style& style = {.width = 2}, std::int64_t scale = 1);
```

## What It Does

[`draw::boxes`](boxes.md) with a name on each: a filled tag of the box's colour above it (inside it at the top of the picture), with the name in black or white, whichever reads better.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const pluss::Series& boxes`
: `[N, 4]` as left, top, right, bottom.

`const std::vector<std::string>& names`
: One name per box.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

`std::int64_t scale`
: The size of the letters, as for [`draw::text`](text.md).

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `boxes` is not `[N, 4]`, `names` does not have one name per box, `scale` is not positive, or the style is invalid.

## Practical Examples

### Example 1

A name above the box.

<!-- example: NodeV/reference/draw/labelled_boxes_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  // A box with a name: a tag of the box's colour above it, with the name in black or white, whichever reads better.
  const auto canvas = pluss::series::zeros({1, 24, 40}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({4.0f, 12.0f, 36.0f, 22.0f}).reshape({1, 4});
  std::cout << art(insight::draw::labelled_boxes(canvas, boxes, {"cat"}));
}
```

Output

```text
........................................
........................................
....###################.................
....###############.###.................
....###############.###.................
....##...###..###.....#.................
....#.###.####.####.###.................
....#.######...####.###.................
....#.###.#.##.####.#.#.................
....##...###....####.##.................
....###################.................
....###################.................
....################################....
....################################....
....##............................##....
....##............................##....
....##............................##....
....##............................##....
....##............................##....
....##............................##....
....################################....
....################################....
........................................
........................................
```
<!-- /example -->

### Example 2

A box at the top.

<!-- example: NodeV/reference/draw/labelled_boxes_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  // At the top of the picture the tag goes inside the box.
  const auto canvas = pluss::series::zeros({1, 20, 40}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({4.0f, 0.0f, 36.0f, 18.0f}).reshape({1, 4});
  std::cout << art(insight::draw::labelled_boxes(canvas, boxes, {"dog"}));
}
```

Output

```text
....################################....
....#####.##########################....
....#####.#############...........##....
....##..#.##...###...##...........##....
....#.##..#.###.#.##..#...........##....
....#.###.#.###.#.##..#...........##....
....#.##..#.###.##..#.#...........##....
....##..#.##...######.#...........##....
....##############...##...........##....
....###################...........##....
....##............................##....
....##............................##....
....##............................##....
....##............................##....
....##............................##....
....##............................##....
....################################....
....################################....
........................................
........................................
```
<!-- /example -->

### Example 3

Several boxes.

<!-- example: NodeV/reference/draw/labelled_boxes_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Channel 0 of a picture as characters: # where the value is above 0, . elsewhere.
std::string art(const pluss::Series& image) {
  const auto plane = image.select(0, 0).to(pluss::ScalarType::Float32).contiguous();
  const auto v = plane.flatten().items<float>();
  std::string out;
  for (std::int64_t r = 0; r < plane.size(0); ++r) {
    for (std::int64_t c = 0; c < plane.size(1); ++c) out += v[r * plane.size(1) + c] > 0 ? '#' : '.';
    out += "\n";
  }
  return out;
}

int main() {
  // Two boxes, a thin outline and bigger letters.
  const auto canvas = pluss::series::zeros({1, 30, 60}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({2.0f, 12.0f, 28.0f, 28.0f, 32.0f, 12.0f, 58.0f, 28.0f}).reshape({2, 4});
  std::cout << art(insight::draw::labelled_boxes(canvas, boxes, {"a", "b"}, {.width = 1}, 1));
}
```

Output

```text
............................................................
............................................................
..#######.......................#######.....................
..#######.......................#.#####.....................
..#######.......................#.#####.....................
..##..###.......................#.#..##.....................
..####.##.......................#..##.#.....................
..##...##.......................#.###.#.....................
..#.##.##.......................#..##.#.....................
..##....#.......................#.#..##.....................
..#######.......................#######.....................
..#######.......................#######.....................
..##########################....##########################..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..#........................#....#........................#..
..##########################....##########################..
............................................................
............................................................
```
<!-- /example -->

### Example 4

Calls that are refused.

<!-- example: NodeV/reference/draw/labelled_boxes_4.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto canvas = pluss::series::zeros({1, 24, 40}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({4.0f, 12.0f, 36.0f, 22.0f}).reshape({1, 4});
  attempt([&] { (void)insight::draw::labelled_boxes(canvas, boxes, {"cat", "dog"}); });
  attempt([&] { (void)insight::draw::labelled_boxes(canvas, boxes, {"cat"}, {.width = 2}, 0); });
}
```

Output

```text
insight::draw::labelled_boxes: expected boxes shaped [N, 4] and a name for each
insight::draw::labelled_boxes: scale must be positive
```
<!-- /example -->

## See Also

- [`draw::boxes`](boxes.md)
- [`draw::text`](text.md)

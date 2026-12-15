<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::text`

Writes words on a picture.

## Signature

```cpp
pluss::Series pluss::ai::insight::draw::text(
    const pluss::Series& image, const std::string& words,
    pluss::ai::insight::draw::Point at,
    const pluss::ai::insight::draw::Style& style = {}, std::int64_t scale = 1);
```

## What It Does

Writes `words` in the built-in letters, with `at` the top left corner of the first. A letter is 5 x 8 pixels at scale 1, with a pixel between letters, and `\n` starts a new line one pixel below the letters above. Printable ASCII is covered; any other character is shown as `?`. The style's `width` does not apply. [`draw::text_size`](text_size.md) says how much room the words take.

## Parameters

`const pluss::Series& image`
: `[channels, height, width]`, any type. It is not changed.

`const std::string& words`
: What to write.

`pluss::ai::insight::draw::Point at`
: The top left corner of the first letter.

`const pluss::ai::insight::draw::Style& style`
: Colour, outline width and opacity. See [`Style`](Style.md).

`std::int64_t scale`
: Each pixel of a letter becomes a `scale` x `scale` block. Positive.

## Returns

A new Series with the shape and type of `image`.

## Errors

A `pluss::Error` when `image` is not three-dimensional, `scale` is not positive, or `at` or the style is invalid.

## Practical Examples

### Example 1

Words.

<!-- example: NodeV/reference/draw/text_1.cpp -->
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
  // Words in the built-in letters, 5 x 8 pixels each, from the top left corner of the first.
  const auto canvas = pluss::series::zeros({1, 10, 20}, pluss::ScalarType::UInt8);
  std::cout << art(insight::draw::text(canvas, "Hi 42", {1, 1}));
}
```

Output

```text
....................
.#...#...#..........
.#...#..............
.#...#..##..........
.#####...#.........#
.#...#...#.........#
.#...#...#..........
.#...#..###.........
....................
....................
```
<!-- /example -->

### Example 2

Lines and scale.

<!-- example: NodeV/reference/draw/text_2.cpp -->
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
  // scale makes every pixel of a letter a block; a newline starts a new line.
  const auto canvas = pluss::series::zeros({1, 20, 24}, pluss::ScalarType::UInt8);
  std::cout << art(insight::draw::text(canvas, "A\nB", {1, 1}, {}, 1));
  std::cout << "\n";
  std::cout << art(insight::draw::text(canvas, "A", {1, 1}, {}, 2));
}
```

Output

```text
........................
...#....................
..#.#...................
.#...#..................
.#...#..................
.#####..................
.#...#..................
.#...#..................
........................
........................
.####...................
.#...#..................
.#...#..................
.####...................
.#...#..................
.#...#..................
.####...................
........................
........................
........................

........................
.....##.................
.....##.................
...##..##...............
...##..##...............
.##......##.............
.##......##.............
.##......##.............
.##......##.............
.##########.............
.##########.............
.##......##.............
.##......##.............
.##......##.............
.##......##.............
........................
........................
........................
........................
........................
```
<!-- /example -->

### Example 3

Characters outside the font.

<!-- example: NodeV/reference/draw/text_3.cpp -->
```cpp
#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // A letter that is not in the font shows as a question mark; opacity and colour apply as for a shape.
  const auto canvas = pluss::series::full({1, 10, 12}, 50.0, pluss::ScalarType::UInt8);
  const auto out = insight::draw::text(canvas, "~\xc3\xa9", {1, 1}, {.color = {200}, .opacity = 0.5});
  std::cout << "largest value " << values(out.max()) << ", smallest " << values(out.min()) << "\n";
}
```

Output

```text
largest value 125, smallest 50
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/draw/text_4.cpp -->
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
  attempt([] { (void)insight::draw::text(pluss::series::zeros({1, 10, 20}, pluss::ScalarType::UInt8), "x", {1, 1}, {}, 0); });
}
```

Output

```text
insight::draw::text: scale must be positive
```
<!-- /example -->

## See Also

- [`draw::text_size`](text_size.md)
- [`draw::labelled_boxes`](labelled_boxes.md)
- [`Style`](Style.md)
- [`draw::paint`](paint.md)

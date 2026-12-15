<!-- pluss-hand-authored -->

# `pluss::ai::insight::draw::text_size`

How much room words take.

## Signature

```cpp
pluss::ai::insight::draw::Point pluss::ai::insight::draw::text_size(
    const std::string& words, std::int64_t scale = 1);
```

## What It Does

The width and height in pixels that [`draw::text`](text.md) would take for `words` at `scale`: use it to place text, for instance to centre it or to put it against an edge.

## Parameters

`const std::string& words`
: What would be written.

`std::int64_t scale`
: As for `text`. Positive.

## Returns

A `Point` whose `x` is the width and `y` the height.

## Errors

A `pluss::Error` when `scale` is not positive.

## Practical Examples

### Example 1

One line.

<!-- example: NodeV/reference/draw/text_size_1.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto size = insight::draw::text_size("Hi 42");
  std::cout << size.x << " x " << size.y << "\n";
}
```

Output

```text
29 x 8
```
<!-- /example -->

### Example 2

Lines and scales.

<!-- example: NodeV/reference/draw/text_size_2.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Lines make it taller and its width is the widest line; scale multiplies both.
  for (const std::int64_t scale : {1, 2, 3}) {
    const auto size = insight::draw::text_size("ab\nc", scale);
    std::cout << "scale " << scale << ": " << size.x << " x " << size.y << "\n";
  }
}
```

Output

```text
scale 1: 11 x 17
scale 2: 22 x 34
scale 3: 33 x 51
```
<!-- /example -->

### Example 3

Centring.

<!-- example: NodeV/reference/draw/text_size_3.cpp -->
```cpp
#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Use it to centre words: a 40 pixel wide picture and the left edge that centres "OK".
  const auto size = insight::draw::text_size("OK");
  std::cout << (40.0 - size.x) / 2.0 << "\n";
}
```

Output

```text
14.5
```
<!-- /example -->

### Example 4

A call that is refused.

<!-- example: NodeV/reference/draw/text_size_4.cpp -->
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
  attempt([] { (void)insight::draw::text_size("x", 0); });
}
```

Output

```text
insight::draw::text_size: scale must be positive
```
<!-- /example -->

## See Also

- [`draw::text`](text.md)
- [`Point`](Point.md)

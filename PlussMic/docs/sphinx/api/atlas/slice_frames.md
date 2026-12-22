<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fda8af3f9606 -->

# Atlas::slice_frames

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::slice_frames(std::int64_t start, std::int64_t stop) const
```

## What It Does

Keeps the frames from `start` up to but not including `stop`. Negative bounds count from the end, bounds beyond the stack are held to its edge, and a stop before the start gives an atlas with no frames. The depth labels of the kept frames come with them.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first frame kept; negative counts from the end. |
| `stop` | Where to stop, not included; negative counts from the end. |

## Returns

An `Atlas` with the frames kept.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

The middle frame.

<!-- example: table/reference/atlas/slice_frames_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.slice_frames(1, 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 1 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 2
depth labels  | Note: tue to tue
========================================================================================================================
```
<!-- /example -->

### Example 2

Negative bounds count from the end.

<!-- example: table/reference/atlas/slice_frames_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.slice_frames(-2, -1).label().values() << "\n";
  return 0;
}
```

Output

```text
0  tue
ptype: Note
```
<!-- /example -->

### Example 3

Bounds beyond the stack are held to its edge.

<!-- example: table/reference/atlas/slice_frames_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.slice_frames(1, 99).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

A stop before the start gives an atlas with no frames.

<!-- example: table/reference/atlas/slice_frames_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.slice_frames(2, 1).depth() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/slice_frames_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.slice_frames(0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice_frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
slice_frames: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`head`](head.md): the first frames
- [`tail`](tail.md): the last frames
- [`dloc`](dloc.md): one frame by position

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="show.html">
    <span class="label">Previous</span>
    <span class="title">show</span>
  </a>
  <a class="next-link" href="sort_depth.html">
    <span class="label">Next</span>
    <span class="title">sort_depth</span>
  </a>
</div>

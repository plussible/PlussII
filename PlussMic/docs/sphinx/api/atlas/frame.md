<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c9f70ec86ffe -->

# Atlas::frame

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::table::Atlas::frame(std::int64_t index) const
```

## What It Does

Returns one frame of the stack by its position (its depth index). A negative index counts from the end, so `-1` is the last frame.

## Parameters

| Parameter | Meaning |
|---|---|
| `i` | The depth index. Negative values count from the end; the valid range is `-depth()` to `depth() - 1`. |

## Returns

A `DataFrame`: the frame at that depth.

## Errors

Raises `pluss::Error` when the index is outside the stack, and when the atlas was declared without a value.

## Practical Examples

### Example 1

The first frame.

<!-- example: table/reference/atlas/frame_1.cpp -->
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
  });
  std::cout << data.frame(0) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
2    | 4      30    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

A negative index counts from the end.

<!-- example: table/reference/atlas/frame_2.cpp -->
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
  });
  std::cout << data.frame(-1) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 2      40    
1    | 7      50    
2    | 1      60    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

The frame is an ordinary `DataFrame`, so its own methods apply.

<!-- example: table/reference/atlas/frame_3.cpp -->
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
  });
  std::cout << data.frame(1).nfeatures() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: the index is outside the stack.

<!-- example: table/reference/atlas/frame_4.cpp -->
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
  });
  try {
    std::cout << data.frame(5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frame: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frame: Atlas: frame index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/frame_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frame: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frame: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dloc`](dloc.md): the same call under the name used with `loc`
- [`loc`](loc.md): read a frame by its label
- [`frames`](frames.md): every frame at once
- [`squeeze`](squeeze.md): the only frame of a depth-1 atlas

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow.html">
    <span class="label">Previous</span>
    <span class="title">flow</span>
  </a>
  <a class="next-link" href="frames.html">
    <span class="label">Next</span>
    <span class="title">frames</span>
  </a>
</div>

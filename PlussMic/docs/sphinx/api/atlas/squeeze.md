<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 180182122e2f -->

# Atlas::squeeze

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::table::Atlas::squeeze() const
```

## What It Does

Turns an atlas of exactly one frame into that frame. It is the way back from a stack of depth 1 to the flat form.

## Parameters

None.

## Returns

A `DataFrame`: the only frame of the atlas.

## Errors

Raises `pluss::Error` when the depth is not 1, and when the atlas was declared without a value.

## Practical Examples

### Example 1

A one-frame atlas becomes its frame.

<!-- example: table/reference/atlas/squeeze_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << data.squeeze() << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | 3    
1    | 1    
2    | 4    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

A depth selection first, then the frame.

<!-- example: table/reference/atlas/squeeze_2.cpp -->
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
  std::cout << data.head(1).squeeze() << "\n";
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

### Example 3

The result is the same frame that `frame(0)` gives.

<!-- example: table/reference/atlas/squeeze_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.squeeze().ncases() == data.frame(0).ncases()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: more than one frame.

<!-- example: table/reference/atlas/squeeze_4.cpp -->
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
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
squeeze: Atlas::squeeze requires depth == 1
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/squeeze_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
squeeze: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frame`](frame.md): a frame by position
- [`head`](head.md): the first frames

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort_depth.html">
    <span class="label">Previous</span>
    <span class="title">sort_depth</span>
  </a>
  <a class="next-link" href="sum_depth.html">
    <span class="label">Next</span>
    <span class="title">sum_depth</span>
  </a>
</div>

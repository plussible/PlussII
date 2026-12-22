<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 299768aa1d16 -->

# Atlas::dloc

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::table::Atlas::dloc(std::int64_t index) const
```

## What It Does

Returns one frame by its position, exactly as [`frame`](frame.md) does. The name pairs with [`loc`](loc.md): `dloc` is by position, `loc` is by label.

## Parameters

| Parameter | Meaning |
|---|---|
| `i` | The depth index; negative values count from the end. |

## Returns

A `DataFrame`: the frame at that depth.

## Errors

Raises `pluss::Error` when the position is outside the stack, and when the atlas was declared without a value.

## Practical Examples

### Example 1

The first frame by position.

<!-- example: table/reference/atlas/dloc_1.cpp -->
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
  std::cout << data.dloc(0) << "\n";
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

A negative position counts from the end.

<!-- example: table/reference/atlas/dloc_2.cpp -->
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
  std::cout << data.dloc(-1) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 5      70    
1    | 5      80    
2    | 9      90    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

Position ignores the depth labels.

<!-- example: table/reference/atlas/dloc_3.cpp -->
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
  std::cout << data.dloc(1) << "\n";
  std::cout << data.loc("tue") << "\n";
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

### Example 4

An error: the position is outside the stack.

<!-- example: table/reference/atlas/dloc_4.cpp -->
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
    std::cout << data.dloc(2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dloc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dloc: Atlas: frame index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/dloc_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.dloc(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dloc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dloc: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frame`](frame.md): the same call
- [`loc`](loc.md): read by label

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth.html">
    <span class="label">Previous</span>
    <span class="title">depth</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>

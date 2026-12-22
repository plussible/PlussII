<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c74e0e3d64c5 -->

# Atlas::tail

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::tail(std::int64_t n = 5) const
```

## What It Does

Keeps the last `n` frames. The depth labels, when there are some, are cut to match. Asking for more than there are keeps them all.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many frames to keep, counted from the end (default 5). Values below 0 act as 0 and values above the depth act as the depth. |

## Returns

An `Atlas` of at most `n` frames.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

The default is five, which keeps a small stack whole.

<!-- example: table/reference/atlas/tail_1.cpp -->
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
  std::cout << data.tail().frame(0) << "\n";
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

Keep the last frame.

<!-- example: table/reference/atlas/tail_2.cpp -->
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
  std::cout << data.tail(1).frame(0) << "\n";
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

The labels follow.

<!-- example: table/reference/atlas/tail_3.cpp -->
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
  std::cout << data.tail(2).label().values() << "\n";
  return 0;
}
```

Output

```text
0  tue
1  wed
ptype: Note
```
<!-- /example -->

### Example 4

A count of zero or less keeps nothing.

<!-- example: table/reference/atlas/tail_4.cpp -->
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
  std::cout << data.tail(0).depth() << "\n";
  std::cout << data.tail(-3).depth() << "\n";
  return 0;
}
```

Output

```text
0
0
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/tail_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tail(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tail: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tail: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`head`](head.md): the first frames

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sum_depth.html">
    <span class="label">Previous</span>
    <span class="title">sum_depth</span>
  </a>
  <a class="next-link" href="tl.html">
    <span class="label">Next</span>
    <span class="title">tl</span>
  </a>
</div>

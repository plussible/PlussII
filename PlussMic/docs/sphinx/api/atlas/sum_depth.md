<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e041ae33a17e -->

# Atlas::sum_depth

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::table::Atlas::sum_depth(bool skipnull = true) const
```

## What It Does

Adds up the frames case by case: the result is a frame whose every value is the sum, over all the frames, of that feature at that case.

## Parameters

| Parameter | Meaning |
|---|---|
| `skipnull` | True (default) leaves a missing value out of the reduction; false makes the result missing wherever one is. |

## Returns

A `DataFrame` of the shape of one frame.

## Errors

Raises `pluss::Error` when the atlas has no frames, and when the atlas was declared without a value.

## Practical Examples

### Example 1

The sum across the two dates, case by case.

<!-- example: table/reference/atlas/sum_depth_1.cpp -->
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
  std::cout << data.sum_depth() << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 5      50    
1    | 8      70    
2    | 5      90    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

A missing value is left out by default.

<!-- example: table/reference/atlas/sum_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.sum_depth() << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 5    
1    | 5    
2    | 9    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

With `skipnull` false a missing value makes the result missing.

<!-- example: table/reference/atlas/sum_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.sum_depth(false) << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 5    
1    | NULL 
2    | 9    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

A stack of one frame returns that frame.

<!-- example: table/reference/atlas/sum_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}}),
  });
  std::cout << data.sum_depth() << "\n";
  return 0;
}
```

Output

```text
============
     | price
------------
0    | 1    
1    | 2    
2    | 3    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: an atlas with no frames.

<!-- example: table/reference/atlas/sum_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  try {
    std::cout << data.sum_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum_depth: Atlas depth reduction requires at least one frame
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/sum_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.sum_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum_depth: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mean_depth`](mean_depth.md): another reduction across depth
- [`aggregate_depth`](aggregate_depth.md): a reduction of your own

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="squeeze.html">
    <span class="label">Previous</span>
    <span class="title">squeeze</span>
  </a>
  <a class="next-link" href="tail.html">
    <span class="label">Next</span>
    <span class="title">tail</span>
  </a>
</div>

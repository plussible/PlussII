<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f14c09805f4f -->

# Catalog::observe

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::observe(std::int64_t row) const
```

## What It Does

Shows one entry of every key as a small catalog with a `dtype` and a `value` key.

## Parameters

| Parameter | Meaning |
|---|---|
| `row` | The entry position, counted from 0; negative counts from the end. |

## Returns

A new `Catalog` with one row for every key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The entry at a position, as one value per key.

<!-- example: kindle/reference/catalog/observe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.observe(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [dtype, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
dtype                    | Note         | Note             | 2       | [Series<float64>, Series<float64>]               
value                    | Note         | Note             | 2       | [5, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

A negative position counts from the end.

<!-- example: kindle/reference/catalog/observe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.observe(-1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [dtype, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
dtype                    | Note         | Note             | 2       | [Series<float64>, Series<float64>]               
value                    | Note         | Note             | 2       | [12, 8]                                          
========================================================================================================================
```
<!-- /example -->

### Example 3

On keys of different types the values are shown as text.

<!-- example: kindle/reference/catalog/observe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"t", Stream(pluss::make_note({"a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.observe(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [dtype, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
dtype                    | Note         | Note             | 2       | [Note<utf8>, Series<float64>]                    
value                    | Note         | Note             | 2       | [a, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the position must be inside the catalog.

<!-- example: kindle/reference/catalog/observe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.observe(9) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "observe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
observe: Catalog::observe: row 9 is outside 0..3 (a negative row counts from the end)
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/observe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.observe(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "observe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
observe: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`zoom`](zoom.md): show a range of entries
- [`take`](take.md): keep entries by position

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nt.html">
    <span class="label">Previous</span>
    <span class="title">nt</span>
  </a>
  <a class="next-link" href="payloads.html">
    <span class="label">Next</span>
    <span class="title">payloads</span>
  </a>
</div>

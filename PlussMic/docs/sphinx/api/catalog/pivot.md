<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 29ec0e4be441 -->

# Catalog::pivot

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::pivot(std::string_view label_key, std::string_view key_key, std::string_view value_key, bool dropnull_keys = true) const
```

## What It Does

Turns the values of one key into keys: each distinct value of `key_key` becomes a key, each distinct value of `label_key` a row, and `value_key` fills the cells. Each pair must appear once; for repeated pairs use `pivot_table`.

## Parameters

| Parameter | Meaning |
|---|---|
| `label_key` | The key whose values become the row labels. |
| `key_key` | The key whose values become the new keys. |
| `value_key` | The key that fills the cells. |
| `dropnull_keys` | True (default) leaves out rows whose label or key value is missing; false keeps them. |

## Returns

A new `Catalog`, labelled by the row values.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Rows of `region`, keys from `q`, values from `amt`.

<!-- example: kindle/reference/catalog/pivot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot("region", "q", "amt") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [10, 30]                                         
q2                       | Series       | Series[float64]  | 2       | [20, 40]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

The labels of the result are the row values.

<!-- example: kindle/reference/catalog/pivot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto wide = sales.pivot("region", "q", "amt");
  std::cout << wide.labels().values() << "\n";
  return 0;
}
```

Output

```text
0  N
1  S
ptype: Note
```
<!-- /example -->

### Example 3

Missing key values are dropped by default.

<!-- example: kindle/reference/catalog/pivot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1"}))},
      {"amt", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << sales.pivot("region", "q", "amt", false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [q1]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a key must exist.

<!-- example: kindle/reference/catalog/pivot_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.pivot("region", "zzz", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot: Catalog::pivot: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a repeated pair of region and quarter has no single value.

<!-- example: kindle/reference/catalog/pivot_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N"}))},
      {"q", Stream(pluss::make_note({"q1", "q1"}))},
      {"amt", Stream(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << sales.pivot("region", "q", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot: Catalog::pivot: duplicate case/feature pairs found; use pivot_table with an aggregation op
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/pivot_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.pivot("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot: Catalog::pivot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pivot_table`](pivot_table.md): combine repeated pairs
- [`lengthen`](lengthen.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="percentiles.html">
    <span class="label">Previous</span>
    <span class="title">percentiles</span>
  </a>
  <a class="next-link" href="pivot_table.html">
    <span class="label">Next</span>
    <span class="title">pivot_table</span>
  </a>
</div>

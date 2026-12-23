<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1fff720cce94 -->

# Catalog::align

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::align(const pluss::kindle::Stream& new_labels) const
pluss::kindle::Catalog pluss::kindle::Catalog::align(const pluss::kindle::Stream& new_labels, std::optional<double> fill) const
```

## What It Does

Puts the entries in the order of a list of labels, adding missing entries for labels the catalog does not have.

## Parameters

| Parameter | Meaning |
|---|---|
| `new_labels` | The labels the result takes, in order. |
| `fill` | A number for the entries that were missing; without it they are missing. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Put the entries in the order of new labels; a label the catalog lacks gives a missing value.

<!-- example: kindle/reference/catalog/align_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data0 = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = data0.labels().set(pluss::make_note({"a", "b"}));
  std::cout << data.align(Stream(pluss::make_note({"b", "a", "c"}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [2, 1, NULL]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

With a fill the missing entries get that number.

<!-- example: kindle/reference/catalog/align_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data0 = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = data0.labels().set(pluss::make_note({"a", "b"}));
  std::cout << data.align(Stream(pluss::make_note({"b", "a", "c"})), 0.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [2, 1, 0]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

A catalog with no labels of its own is labelled by position, so text labels match nothing.

<!-- example: kindle/reference/catalog/align_3.cpp -->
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
  std::cout << data.align(Stream(pluss::make_note({"a"}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 1       | [NULL]                                           
w                        | Series       | Series[float64]  | 1       | [NULL]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/align_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  Catalog none;
  try {
    std::cout << none.align(Stream(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`labels`](labels.md): set the labels
- [`conform`](conform.md): align the keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="aggregate.html">
    <span class="label">Previous</span>
    <span class="title">aggregate</span>
  </a>
  <a class="next-link" href="all.html">
    <span class="label">Next</span>
    <span class="title">all</span>
  </a>
</div>

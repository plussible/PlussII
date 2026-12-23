<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0d1038a3e82c -->

# Catalog::assign

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::string_view key, const pluss::kindle::Stream& value) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::string_view key, const std::function<pluss::kindle::Stream(const pluss::kindle::Catalog&)>& expr) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(pluss::msharp::RangeView::Of<std::pair<std::string, pluss::kindle::Stream>> assignments) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::initializer_list<std::pair<std::string_view, pluss::kindle::Stream>> assignments) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::initializer_list<NamedStream> assignments) const
```

## What It Does

Gives a catalog with keys added or replaced. The original is unchanged; for in-place writing use `set`.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to add or replace. |
| `value` | The stream to store under it. |
| `expr` | A function from the catalog to the stream, so the new key can be computed from the others. |
| `assignments` | Several keys at once: name and stream pairs. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Add a key from a stream.

<!-- example: kindle/reference/catalog/assign_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.assign("double", data.keys("score") * 2.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, double]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
double                   | Series       | Series[float64]  | 4       | [6, 2, 8, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Add a key computed from the whole catalog.

<!-- example: kindle/reference/catalog/assign_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.assign("both", [](const Catalog& c) { return c.keys("score") + c.keys("visits"); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, both]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
both                     | Series       | Series[float64]  | 4       | [13, 21, 34, 41]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

Several keys at once.

<!-- example: kindle/reference/catalog/assign_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.assign({{"a", data.keys("score")}, {"b", data.keys("visits")}}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [score, visits, a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
a                        | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
b                        | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

An existing key is replaced, where it is.

<!-- example: kindle/reference/catalog/assign_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.assign("score", data.keys("visits")) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 5

Keys keep their own lengths; nothing is padded.

<!-- example: kindle/reference/catalog/assign_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.assign("short", Stream(pluss::make_series({1.0, 2.0}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, short]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
short                    | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/assign_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.assign("x", Stream(pluss::make_series({1.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "assign: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
assign: Catalog::assign: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`set`](set.md): write in place
- [`insert`](insert.md): add at a position
- [`place`](place.md): add next to a key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="arrange.html">
    <span class="label">Previous</span>
    <span class="title">arrange</span>
  </a>
  <a class="next-link" href="astype.html">
    <span class="label">Next</span>
    <span class="title">astype</span>
  </a>
</div>

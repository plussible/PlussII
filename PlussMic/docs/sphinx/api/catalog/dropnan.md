<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d277760305d4 -->

# Catalog::dropnan

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::dropnan(pluss::msharp::RangeView::Of<std::string_view> keys = {}, bool all = false) const
pluss::kindle::Catalog pluss::kindle::Catalog::dropnan(const NameRange& keys, bool all = false) const  pluss::detail::with_name_span(keys, [&](auto names)  dropnan(pluss::msharp::RangeView::Of<std::string_view>(names), all); })
```

## What It Does

Removes the rows where a key holds NaN, from every key at once, so the keys stay the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys to look at; without them every key. A key that is not numbers cannot hold this value, so it never causes a drop. |
| `all` | False (default) drops a row when any of the keys looked at holds the value; true drops it only when all of them do. |

## Returns

A new `Catalog` with the rows removed. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Drops every row where a key holds NaN.

<!-- example: kindle/reference/catalog/dropnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0, std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.dropnan() << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 4, inf]                                      
visits                   | Series       | Series[float64]  | 3       | [10, 30, 40]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Looks only at the keys named.

<!-- example: kindle/reference/catalog/dropnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0, std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.dropnan(std::vector<std::string_view>{"score"}) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 4, inf]                                      
visits                   | Series       | Series[float64]  | 3       | [10, 30, 40]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

With `all` true, a row goes only when every key looked at holds it.

<!-- example: kindle/reference/catalog/dropnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 4.0}))},
      {"b", Stream(pluss::make_series({5.0, std::numeric_limits<double>::quiet_NaN(), 7.0, 8.0}))},
  });
  std::cout << data.dropnan({}, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 3       | [1, NaN, 4]                                      
b                        | Series       | Series[float64]  | 3       | [5, 7, 8]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

Without `all`, a row goes when any key holds it.

<!-- example: kindle/reference/catalog/dropnan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 4.0}))},
      {"b", Stream(pluss::make_series({5.0, std::numeric_limits<double>::quiet_NaN(), 7.0, 8.0}))},
  });
  std::cout << data.dropnan() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [1, 4]                                           
b                        | Series       | Series[float64]  | 2       | [5, 8]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a named key must exist.

<!-- example: kindle/reference/catalog/dropnan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0, std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.dropnan(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnan: Catalog::dropnan: unknown key 'height'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/dropnan_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.dropnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnan: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropnull`](dropnull.md): drop missing values
- [`fillnan`](fillnan.md): fill instead of drop

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropinvalid.html">
    <span class="label">Previous</span>
    <span class="title">dropinvalid</span>
  </a>
  <a class="next-link" href="dropneginf.html">
    <span class="label">Next</span>
    <span class="title">dropneginf</span>
  </a>
</div>

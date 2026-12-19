<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a9a2e91b85af -->

# Catalog::dropinvalid

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
} pluss::kindle::Catalog pluss::kindle::Catalog::dropinvalid(pluss::msharp::RangeView::Of<std::string_view> keys = {}, bool all = false) const
pluss::kindle::Catalog pluss::kindle::Catalog::dropinvalid(const NameRange& keys, bool all = false) const  pluss::detail::with_name_span(keys, [&](auto names)  dropinvalid(pluss::msharp::RangeView::Of<std::string_view>(names), all); })
```

## What It Does

Removes the rows where a key holds a value that is missing, NaN or infinite, from every key at once, so the keys stay the same length.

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

Drops every row where a key holds a value that is missing, NaN or infinite.

<!-- example: kindle/reference/catalog/dropinvalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), 4.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, true, false}))},
  });
  std::cout << data.dropinvalid() << "\n";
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
score                    | Series       | Series[float64]  | 1       | [3]                                              
visits                   | Series       | Series[float64]  | 1       | [10]                                             
========================================================================================================================
```
<!-- /example -->

### Example 2

Looks only at the keys named.

<!-- example: kindle/reference/catalog/dropinvalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), 4.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, true, false}))},
  });
  std::cout << data.dropinvalid(std::vector<std::string_view>{"score"}) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [3, 4]                                           
visits                   | Series       | Series[float64]  | 2       | [10, NULL]                                       
========================================================================================================================
```
<!-- /example -->

### Example 3

With `all` true, a row goes only when every key looked at holds it.

<!-- example: kindle/reference/catalog/dropinvalid_3.cpp -->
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
  std::cout << data.dropinvalid({}, true) << "\n";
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

<!-- example: kindle/reference/catalog/dropinvalid_4.cpp -->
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
  std::cout << data.dropinvalid() << "\n";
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

<!-- example: kindle/reference/catalog/dropinvalid_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), 4.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, true, false}))},
  });
  try {
    std::cout << data.dropinvalid(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinvalid: Catalog::dropinvalid: unknown key 'height'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/dropinvalid_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.dropinvalid() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinvalid: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropnull`](dropnull.md): drop missing values
- [`fillinvalid`](fillinvalid.md): fill instead of drop

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropinf.html">
    <span class="label">Previous</span>
    <span class="title">dropinf</span>
  </a>
  <a class="next-link" href="dropnan.html">
    <span class="label">Next</span>
    <span class="title">dropnan</span>
  </a>
</div>

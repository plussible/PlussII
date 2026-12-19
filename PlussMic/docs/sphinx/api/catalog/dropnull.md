<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d7b7aebda7e6 -->

# Catalog::dropnull

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::dropnull(pluss::msharp::RangeView::Of<std::string_view> keys = {}, bool all = false) const
pluss::kindle::Catalog pluss::kindle::Catalog::dropnull(const NameRange& keys, bool all = false) const  pluss::detail::with_name_span(keys, [&](auto names)  dropnull(pluss::msharp::RangeView::Of<std::string_view>(names), all); })
} pluss::kindle::Catalog pluss::kindle::Catalog::dropnull(const pluss::table::DataFrame::DropOptions& options) const
```

## What It Does

Removes the rows where a key holds a missing value, from every key at once, so the keys stay the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys to look at; without them every key. |
| `all` | False (default) drops a row when any of the keys looked at holds the value; true drops it only when all of them do. |
| `options` | The same choices as one value: `features` (the keys), `all`, `axis` and `threshold` (the number of present values a row needs; default off). |

## Returns

A new `Catalog` with the rows removed. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Drops every row where a key holds a missing value.

<!-- example: kindle/reference/catalog/dropnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.dropnull() << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 4, 2]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 30, 40]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Looks only at the keys named.

<!-- example: kindle/reference/catalog/dropnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.dropnull(std::vector<std::string_view>{"score"}) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 4, 2]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 30, 40]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

With `all` true, a row goes only when every key looked at holds it.

<!-- example: kindle/reference/catalog/dropnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"b", Stream(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.dropnull({}, true) << "\n";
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
a                        | Series       | Series[float64]  | 3       | [1, NULL, 4]                                     
b                        | Series       | Series[float64]  | 3       | [5, 7, 8]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

Without `all`, a row goes when any key holds it.

<!-- example: kindle/reference/catalog/dropnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"b", Stream(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.dropnull() << "\n";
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

<!-- example: kindle/reference/catalog/dropnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.dropnull(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnull: Catalog::dropnull: unknown key 'height'
```
<!-- /example -->

### Example 6

Drop options as one value: `threshold` keeps rows with at least that many present values.

<!-- example: kindle/reference/catalog/dropnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::DataFrame::DropOptions options;
  options.threshold = 2;
  std::cout << data.dropnull(options) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 4, 2]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 30, 40]                                     
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/dropnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.dropnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnull: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill instead of drop
- [`shownull`](shownull.md): show the rows

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropneginf.html">
    <span class="label">Previous</span>
    <span class="title">dropneginf</span>
  </a>
  <a class="next-link" href="dropposinf.html">
    <span class="label">Next</span>
    <span class="title">dropposinf</span>
  </a>
</div>

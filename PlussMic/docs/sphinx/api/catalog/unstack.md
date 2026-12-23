<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f435a7dcb7fb -->

# Catalog::unstack

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::unstack(const pluss::table::DataFrame::UnstackOptions& options) const
pluss::kindle::Catalog pluss::kindle::Catalog::unstack(std::string_view label) const
```

## What It Does

Spreads one level of the entry labels into keys: each distinct value of the level becomes a key, and the other levels stay as labels.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Which level, whether to drop it, the order of the new keys and the separator. |
| `label` | Shorthand for options with only the level set. |

### Unstack options fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `label` | ``std::string`` | `""` | The level of the labels that becomes keys. Empty means the last level. |
| `drop` | ``bool`` | `true` | True removes that level from the labels of the result. |
| `sort` | ``bool`` | `true` | True orders the new keys by value; false keeps first-seen order. |
| `separator` | ``std::string`` | `"_"` | Joins a value key and the level value when several value keys exist. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The values of one level of the labels become keys.

<!-- example: kindle/reference/catalog/unstack_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data_flat = Catalog({
      {"region", Stream(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Stream(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  std::cout << data.unstack("city") << "\n";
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
a                        | Series       | Series[float64]  | 2       | [1, 3]                                           
b                        | Series       | Series[float64]  | 2       | [2, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

Use the options to choose the separator.

<!-- example: kindle/reference/catalog/unstack_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data_flat = Catalog({
      {"region", Stream(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Stream(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  pluss::table::DataFrame::UnstackOptions options;
  options.label = "region";
  options.separator = "|";
  std::cout << data.unstack(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [n, s]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
n                        | Series       | Series[float64]  | 2       | [1, 2]                                           
s                        | Series       | Series[float64]  | 2       | [3, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

With `drop` false the spread level stays in the labels.

<!-- example: kindle/reference/catalog/unstack_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data_flat = Catalog({
      {"region", Stream(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Stream(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  pluss::table::DataFrame::UnstackOptions options;
  options.label = "city";
  options.drop = false;
  std::cout << data.unstack(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 2       | [n, s]                                           
a                        | Series       | Series[float64]  | 2       | [1, 3]                                           
b                        | Series       | Series[float64]  | 2       | [2, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

With `sort` false the new keys follow the order they first appear.

<!-- example: kindle/reference/catalog/unstack_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data_flat = Catalog({
      {"region", Stream(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Stream(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  pluss::table::DataFrame::UnstackOptions options;
  options.label = "city";
  options.sort = false;
  std::cout << data.unstack(options) << "\n";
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
a                        | Series       | Series[float64]  | 2       | [1, 3]                                           
b                        | Series       | Series[float64]  | 2       | [2, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the level must exist.

<!-- example: kindle/reference/catalog/unstack_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data_flat = Catalog({
      {"region", Stream(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Stream(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  try {
    std::cout << data.unstack("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: Catalog::unstack: unknown level 'zzz'
```
<!-- /example -->

### Example 6

An error: a catalog with no labels has nothing to spread.

<!-- example: kindle/reference/catalog/unstack_6.cpp -->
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
    std::cout << data.unstack("v") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: Catalog::unstack: current Catalog has no entry labels
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/unstack_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.unstack("city") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`labels`](labels.md): set the labels
- [`pivot`](pivot.md): spread without labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unsqueeze.html">
    <span class="label">Previous</span>
    <span class="title">unsqueeze</span>
  </a>
  <a class="next-link" href="update.html">
    <span class="label">Next</span>
    <span class="title">update</span>
  </a>
</div>

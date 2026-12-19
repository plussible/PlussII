<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 45aec94fc9a8 -->

# Catalog::rename

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
} pluss::kindle::Catalog pluss::kindle::Catalog::rename(std::initializer_list<std::pair<std::string_view, std::string_view>> mapping) const
pluss::kindle::Catalog pluss::kindle::Catalog::rename(std::string_view from, std::string_view to) const
pluss::kindle::Catalog pluss::kindle::Catalog::rename(const std::unordered_map<std::string, std::string>& mapping) const
```

## What It Does

Gives keys new names, keeping their order and values.

## Parameters

| Parameter | Meaning |
|---|---|
| `from, to` | The old name and the new one. |
| `mapping` | Several renames at once: old name to new name. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Rename one key.

<!-- example: kindle/reference/catalog/rename_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.rename("score", "points") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [points, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
points                   | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Rename several at once with a list of pairs.

<!-- example: kindle/reference/catalog/rename_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.rename({{"score", "points"}, {"visits", "views"}}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [points, views]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
points                   | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
views                    | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A map of names works the same way.

<!-- example: kindle/reference/catalog/rename_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::unordered_map<std::string, std::string> names = {{"visits", "views"}};
  std::cout << data.rename(names) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, views]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
views                    | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the old name must exist.

<!-- example: kindle/reference/catalog/rename_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.rename("height", "tall") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rename: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename: Catalog::rename: unknown key 'height'
```
<!-- /example -->

### Example 5

An error: the new name must not already be a key.

<!-- example: kindle/reference/catalog/rename_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.rename("score", "visits") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rename: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename: Catalog::rename: duplicate target key 'visits'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/rename_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.rename("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rename: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rename_`](rename_.md): rename in place
- [`reorder`](reorder.md): change the order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reduce.html">
    <span class="label">Previous</span>
    <span class="title">reduce</span>
  </a>
  <a class="next-link" href="rename_.html">
    <span class="label">Next</span>
    <span class="title">rename_</span>
  </a>
</div>

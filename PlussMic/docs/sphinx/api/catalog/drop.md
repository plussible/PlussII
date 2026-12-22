<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 49f3d8402319 -->

# Catalog::drop

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::drop(std::string_view field_name) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop(std::span<const std::string_view> field_names) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop(const std::vector<std::string>& field_names) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop(const NameRange& field_names) const  pluss::detail::with_name_span(field_names, [&](auto names)  drop(names); })
pluss::kindle::Catalog pluss::kindle::Catalog::drop(std::initializer_list<std::string_view> keys) const
```

## What It Does

Removes keys, keeping the others in their order.

## Parameters

| Parameter | Meaning |
|---|---|
| `field_name, field_names, keys` | The key, or keys, to remove. |

## Returns

A new `Catalog` without those keys. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Remove one key.

<!-- example: kindle/reference/catalog/drop_1.cpp -->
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
  std::cout << data.drop("score") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Remove several keys.

<!-- example: kindle/reference/catalog/drop_2.cpp -->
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
  std::cout << data.drop({"score", "visits"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=0
keys: []
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
========================================================================================================================
```
<!-- /example -->

### Example 3

A vector of names works the same way.

<!-- example: kindle/reference/catalog/drop_3.cpp -->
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
  const std::vector<std::string_view> gone = {"visits"};
  std::cout << data.drop(gone) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

A vector of strings too.

<!-- example: kindle/reference/catalog/drop_4.cpp -->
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
  const std::vector<std::string> gone = {"visits"};
  std::cout << data.drop(gone) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: every name must be a key.

<!-- example: kindle/reference/catalog/drop_5.cpp -->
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
  try {
    std::cout << data.drop("height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: Catalog::drop: unknown key 'height'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/drop_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.drop("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keys`](keys.md): keep the ones named
- [`rename`](rename.md): change names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="drop_duplicates.html">
    <span class="label">Next</span>
    <span class="title">drop_duplicates</span>
  </a>
</div>

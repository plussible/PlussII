<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0e52ba0ba627 -->

# Catalog::reorder

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::reorder(pluss::msharp::RangeView::Of<std::string_view> keys) const
```

## What It Does

Puts the keys in the order you name. The rows and values are not touched.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys, in the order wanted. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Put the keys in the order you name.

<!-- example: kindle/reference/catalog/reorder_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto result = data.reorder({"visits", "city", "score"});
  for (const auto& key : result.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
visits city score 
```
<!-- /example -->

### Example 2

Name only some: the rest follow.

<!-- example: kindle/reference/catalog/reorder_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto result = data.reorder({"visits"});
  for (const auto& key : result.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
visits city score 
```
<!-- /example -->

### Example 3

The values do not change, only the order of the keys.

<!-- example: kindle/reference/catalog/reorder_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.reorder({"visits", "score"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [visits, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
visits                   | Series       | Series[float64]  | 5       | [10, 20, 30, ..., 50]                            
score                    | Series       | Series[float64]  | 5       | [3, 1, 4, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/reorder_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.reorder({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reorder: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reorder: Catalog::reorder: unknown key 'height'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/reorder_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.reorder({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reorder: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reorder: Catalog::reorder: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`reshuffle`](reshuffle.md): random key order
- [`select`](select.md): choose keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename_.html">
    <span class="label">Previous</span>
    <span class="title">rename_</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>

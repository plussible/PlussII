<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e64c29d5feb3 -->

# Catalog::lengthen

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::lengthen(pluss::msharp::RangeView::Of<std::string_view> id_keys = {}, pluss::msharp::RangeView::Of<std::string_view> value_keys = {}, std::string key_name = "feature", std::string value_name = "value", bool fresh_labels = true) const
```

## What It Does

Turns keys into rows: the keys you name as values become one `feature` key (their names) and one `value` key (their entries), repeated for every entry. The opposite of `pivot`.

## Parameters

| Parameter | Meaning |
|---|---|
| `id_keys` | Keys that stay as they are, repeated for every melted key; default none. |
| `value_keys` | Keys to melt; default every key that is not an id key. |
| `key_name` | Name of the key that holds the melted names; default `feature`. |
| `value_name` | Name of the key that holds the melted values; default `value`. |
| `fresh_labels` | True (default) numbers the result; false keeps no labels. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Id keys stay; every other key becomes rows of a `feature` and a `value` key.

<!-- example: kindle/reference/catalog/lengthen_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_note({"a", "b"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.lengthen({"id"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, feature, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Note         | Note             | 4       | [a, b, a, b]                                     
feature                  | Note         | Note             | 4       | [x, x, y, y]                                     
value                    | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Choose the keys to melt and the names of the two new keys.

<!-- example: kindle/reference/catalog/lengthen_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_note({"a", "b"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.lengthen({"id"}, {"x"}, "var", "val") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, var, val]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Note         | Note             | 2       | [a, b]                                           
var                      | Note         | Note             | 2       | [x, x]                                           
val                      | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

With no id keys every key is melted.

<!-- example: kindle/reference/catalog/lengthen_3.cpp -->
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
  std::cout << data.lengthen() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [feature, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
feature                  | Note         | Note             | 8       | [v, v, v, ..., w]                                
value                    | Series       | Series[float64]  | 8       | [1, 5, 9, ..., 8]                                
========================================================================================================================
```
<!-- /example -->

### Example 4

With `fresh_labels` the result is numbered; without it, it has no labels.

<!-- example: kindle/reference/catalog/lengthen_4.cpp -->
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
  const auto numbered = data.lengthen({}, {}, "feature", "value", true);
  const auto plain = data.lengthen({}, {}, "feature", "value", false);
  std::cout << numbered.labels().has() << " " << plain.labels().has() << "\n";
  return 0;
}
```

Output

```text
0 1
```
<!-- /example -->

### Example 5

An error: a named key must exist.

<!-- example: kindle/reference/catalog/lengthen_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_note({"a", "b"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({3.0, 4.0}))},
  });
  try {
    std::cout << data.lengthen({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lengthen: Catalog::lengthen: unknown id feature 'height'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/lengthen_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.lengthen() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lengthen: Catalog::lengthen: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stack`](stack.md): melt every key at once
- [`pivot`](pivot.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="le.html">
    <span class="label">Previous</span>
    <span class="title">le</span>
  </a>
  <a class="next-link" href="load.html">
    <span class="label">Next</span>
    <span class="title">load</span>
  </a>
</div>

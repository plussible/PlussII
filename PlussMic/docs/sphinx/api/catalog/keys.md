<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3d8e652e477d -->

# Catalog::keys

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
const std::vector<std::string>& pluss::kindle::Catalog::keys() const
pluss::kindle::Stream pluss::kindle::Catalog::keys(std::string_view key) const
pluss::kindle::Catalog pluss::kindle::Catalog::keys(std::span<const std::string_view> field_names) const
pluss::kindle::Catalog pluss::kindle::Catalog::keys(std::initializer_list<std::string_view> field_names) const
pluss::kindle::Catalog pluss::kindle::Catalog::keys(const NameRange& field_names) const
```

## What It Does

Reads the keys: the list of names, one stream by name, or a catalog of some of them.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The name of the stream to read. |
| `names` | The keys to keep, in the order wanted; the result has them in that order. |

## Returns

A vector of names, a `Stream`, or a new `Catalog`, by overload.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The names of the keys, in order.

<!-- example: kindle/reference/catalog/keys_1.cpp -->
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
  const auto& names = data.keys();
  for (const auto& name : names) std::cout << name << "\n";
  return 0;
}
```

Output

```text
score
visits
```
<!-- /example -->

### Example 2

One key by name gives its stream.

<!-- example: kindle/reference/catalog/keys_2.cpp -->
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
  std::cout << data.keys("score") << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  2
Name: score, ptype: Series
```
<!-- /example -->

### Example 3

Several keys give a smaller catalog, in the order asked.

<!-- example: kindle/reference/catalog/keys_3.cpp -->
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
  std::cout << data.keys({"visits", "score"}) << "\n";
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
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

A vector of names works the same way.

<!-- example: kindle/reference/catalog/keys_4.cpp -->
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
  const std::vector<std::string_view> wanted = {"visits"};
  std::cout << data.keys(wanted) << "\n";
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

### Example 5

An error: a key that is not there is refused.

<!-- example: kindle/reference/catalog/keys_5.cpp -->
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
    std::cout << data.keys("height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keys: Catalog: key 'height' not found
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/keys_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.keys("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keys: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`get`](get.md): a stream that may be absent
- [`contains`](contains.md): whether a key exists
- [`drop`](drop.md): remove keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keyaxis.html">
    <span class="label">Previous</span>
    <span class="title">keyaxis</span>
  </a>
  <a class="next-link" href="keywords.html">
    <span class="label">Next</span>
    <span class="title">keywords</span>
  </a>
</div>

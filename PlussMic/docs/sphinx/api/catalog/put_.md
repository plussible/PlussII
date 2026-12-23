<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0afdcfa82cb4 -->

# Catalog::put_

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog& pluss::kindle::Catalog::put_(std::string_view key, const pluss::kindle::Stream& bool_mask, const pluss::kindle::Stream& value)
pluss::kindle::Catalog& pluss::kindle::Catalog::put_(std::string_view key, const pluss::kindle::Stream& bool_mask, double value)
```

## What It Does

Writes a value into one key of this catalog, in the rows where a condition holds. The other keys are left alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to write into. |
| `bool_mask` | One true or false for each row. |
| `value` | A number, or a stream with one value for each row. |

## Returns

A reference to this catalog.

## Errors

Raises `pluss::Error` when the key does not exist, or the flags or value have the wrong length.

## Practical Examples

### Example 1

Write into one key, in place.

<!-- example: kindle/reference/catalog/put__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto low = data.keys("score").lt(2.0);
  data.put_("visits", low, 0.0);
  std::cout << data << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 1, 4]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 0, 30]                                      
========================================================================================================================
```
<!-- /example -->

### Example 2

Write values from a stream.

<!-- example: kindle/reference/catalog/put__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.keys("score").lt(2.0);
  data.put_("score", low, Stream(pluss::make_series({7.0, 7.0, 7.0})));
  std::cout << data << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 7, 4]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

The reference returned allows chaining.

<!-- example: kindle/reference/catalog/put__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.keys("score").lt(2.0);
  std::cout << data.put_("score", low, 0.0).put_("score", data.keys("score").ge(2.0), 9.0) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [9, 0, 9]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/put__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0}))},
  });
  try {
    data.put_("height", Stream(pluss::make_series({true, false})), 0.0);
  } catch (const pluss::Error& e) {
    std::cout << "put_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
put_: Catalog::put_(double): unknown feature 'height'
```
<!-- /example -->

## See Also

- [`put`](put.md): every key, on a copy

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="put.html">
    <span class="label">Previous</span>
    <span class="title">put</span>
  </a>
  <a class="next-link" href="query.html">
    <span class="label">Next</span>
    <span class="title">query</span>
  </a>
</div>

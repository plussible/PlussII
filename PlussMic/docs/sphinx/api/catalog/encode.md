<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 25b90fa4c338 -->

# Catalog::encode

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::encode(std::string_view key, pluss::table::EncodeMode mode = pluss::table::EncodeMode::OneHot, const pluss::table::EncodeOptions& options = {}) const
```

## What It Does

Turns a key of text into numbers: one indicator key for every value (`OneHot`), or one key of value numbers (`Ordinal`).

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to encode. |
| `mode` | `OneHot` (default) or `Ordinal`. |
| `options` | Name prefix, whether to drop the first indicator, whether to sort the values, whether they are ordered. |

### Encode options fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `prefix` | ``std::string`` | `""` | Put before each indicator key name; empty uses the key name and an underscore. |
| `drop_first` | ``bool`` | `false` | True leaves out the first value's indicator, which the others imply. |
| `sort_levels` | ``bool`` | `false` | True orders the values before numbering or spreading them. |
| `ordered` | ``bool`` | `false` | True marks the values as having an order. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

One indicator key for every value of the key.

<!-- example: kindle/reference/catalog/encode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.encode("q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [region, q_q1, q_q2, amt]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 4       | [N, N, S, S]                                     
q_q1                    | Series       | Series[bool]     | 4       | [true, false, true, false]                       
q_q2                    | Series       | Series[bool]     | 4       | [false, true, false, true]                       
amt                      | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

`Ordinal` replaces the key by the number of its value.

<!-- example: kindle/reference/catalog/encode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, q, amt]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 4       | [N, N, S, S]                                     
q                        | Series       | Series[int64]    | 4       | [0, 1, 0, 1]                                     
amt                      | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A prefix and `drop_first` keep one indicator fewer.

<!-- example: kindle/reference/catalog/encode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::EncodeOptions options;
  options.prefix = "is";
  options.drop_first = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::OneHot, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, isq2, amt]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 4       | [N, N, S, S]                                     
isq2                    | Series       | Series[bool]     | 4       | [false, true, false, true]                       
amt                      | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

`sort_levels` numbers the values in sorted order, not first-seen order.

<!-- example: kindle/reference/catalog/encode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"q", Stream(pluss::make_note({"b", "a", "b"}))},
  });
  pluss::table::EncodeOptions options;
  options.sort_levels = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [q]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q                        | Series       | Series[int64]    | 3       | [1, 0, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

`ordered` marks the numbers as an order; the numbers shown do not change.

<!-- example: kindle/reference/catalog/encode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::EncodeOptions options;
  options.ordered = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, q, amt]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 4       | [N, N, S, S]                                     
q                        | Series       | Series[int64]    | 4       | [0, 1, 0, 1]                                     
amt                      | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the key must exist.

<!-- example: kindle/reference/catalog/encode_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.encode("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
encode: Catalog::encode: unknown key 'zzz'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/encode_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.encode("q") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
encode: Catalog::encode: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`factor`](factor.md): the numbers and the values as two keys
- [`bucketize`](bucketize.md): bins for numbers

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="end.html">
    <span class="label">Next</span>
    <span class="title">end</span>
  </a>
</div>

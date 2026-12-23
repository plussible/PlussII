<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2148f974b73f -->

# Catalog::put

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::put(const pluss::kindle::Stream& bool_mask, const pluss::kindle::Stream& value) const
pluss::kindle::Catalog pluss::kindle::Catalog::put(const pluss::kindle::Stream& bool_mask, double value) const
```

## What It Does

Writes a value into every key, in the rows where a condition holds. Use `put_` to write into one key only.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | One true or false for each row; true rows are written. |
| `value` | A number, or a stream with one value for each row or a single value. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the flags do not have one value for each row, when the value has another length, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Write a number where the condition holds.

<!-- example: kindle/reference/catalog/put_1.cpp -->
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
  const auto low = data.keys("score").lt(2.0);
  std::cout << data.put(low, 0.0) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [3, 0, 4, ..., 5]                                
visits                   | Series       | Series[float64]  | 5       | [10, 0, 30, ..., 50]                             
========================================================================================================================
```
<!-- /example -->

### Example 2

Write values from a stream, one for each row.

<!-- example: kindle/reference/catalog/put_2.cpp -->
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
  const auto low = data.keys("score").lt(2.0);
  const auto fresh = Stream(pluss::make_series({-1.0, -2.0, -3.0, -4.0, -5.0}));
  std::cout << data.put(low, fresh) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [3, -2, 4, ..., 5]                               
visits                   | Series       | Series[float64]  | 5       | [10, -2, 30, ..., 50]                            
========================================================================================================================
```
<!-- /example -->

### Example 3

A single value in a stream goes to every flagged row.

<!-- example: kindle/reference/catalog/put_3.cpp -->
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
  const auto low = data.keys("score").lt(2.0);
  std::cout << data.put(low, Stream(pluss::make_series({99.0}))) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [3, 99, 4, ..., 5]                               
visits                   | Series       | Series[float64]  | 5       | [10, 99, 30, ..., 50]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

On a ragged catalog an absent entry is never written.

<!-- example: kindle/reference/catalog/put_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto flags = Stream(pluss::make_series({true, false, true, false, true}));
  std::cout << data.put(flags, 0.0) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [0, 1, 0, ..., 0]                                
visits                   | Series       | Series[float64]  | 3       | [0, 20, 0]                                       
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: one flag for each row.

<!-- example: kindle/reference/catalog/put_5.cpp -->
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
  try {
    std::cout << data.put(Stream(pluss::make_series({true})), 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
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
score                    | Series       | Series[float64]  | 5       | [0, 1, 4, ..., 5]                                
visits                   | Series       | Series[float64]  | 5       | [0, 20, 30, ..., 50]                             
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/put_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.put(Stream(pluss::make_series({true})), 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
put: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`put_`](put_.md): one key only, in place
- [`filter`](filter.md): keep rows instead
- [`mask`](mask.md): blank out values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ptypes.html">
    <span class="label">Previous</span>
    <span class="title">ptypes</span>
  </a>
  <a class="next-link" href="put_.html">
    <span class="label">Next</span>
    <span class="title">put_</span>
  </a>
</div>

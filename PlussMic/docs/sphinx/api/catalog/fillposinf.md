<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c9d853169420 -->

# Catalog::fillposinf

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::fillposinf(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces positive infinity with one value, in every key that can hold it.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The replacement: a number, text or other `pluss::mic::FillValue`. Keys of a type that cannot hold it are left as they are. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Replaces positive infinity with a number.

<!-- example: kindle/reference/catalog/fillposinf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.fillposinf(0.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, NaN, -inf, 0]                                
visits                   | Series       | Series[float64]  | 4       | [10, 20, NULL, 40]                               
========================================================================================================================
```
<!-- /example -->

### Example 2

A fill value built from a number.

<!-- example: kindle/reference/catalog/fillposinf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.fillposinf(pluss::mic::FillValue(-1)) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, NaN, -inf, -1]                               
visits                   | Series       | Series[float64]  | 4       | [10, 20, NULL, 40]                               
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: these fills need a number, and text is refused.

<!-- example: kindle/reference/catalog/fillposinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, false, true}))},
  });
  pluss::mic::FillValue text("none");
  try {
    std::cout << data.fillposinf(text) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillposinf: Catalog::fillposinf: this fill needs a number, not text
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/fillposinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.fillposinf(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillposinf: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill missing values
- [`dropinvalid`](dropinvalid.md): drop the rows instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull_.html">
    <span class="label">Previous</span>
    <span class="title">fillnull_</span>
  </a>
  <a class="next-link" href="filter.html">
    <span class="label">Next</span>
    <span class="title">filter</span>
  </a>
</div>

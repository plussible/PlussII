<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 67568b96d67b -->

# Catalog::freq

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::freq(FreqOptions options = {}) const
```

## What It Does

Counts how often each value of each key occurs, most common first.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | How many values to keep per key and whether missing values count. |

### Frequency options fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `top` | ``std::int64_t`` | `0` | Keep only this many of the most common values per key; 0 keeps all. |
| `dropnull` | ``bool`` | `true` | True leaves missing values out of the count. |

## Returns

A new `Catalog` of counts.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

For each key, how many times each value occurs. The values themselves are the labels of each key.

<!-- example: kindle/reference/catalog/freq_1.cpp -->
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
  const auto counts = sales.freq();
  std::cout << counts << "\n" << counts.get("q")->label().value() << "\n";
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
region                   | Series       | Series[int64]    | 2       | [2, 2]                                           
q                        | Series       | Series[int64]    | 2       | [2, 2]                                           
amt                      | Series       | Series[int64]    | 4       | [1, 1, 1, 1]                                     
========================================================================================================================

0  q1
1  q2
ptype: Note
```
<!-- /example -->

### Example 2

Only the most common value of each key.

<!-- example: kindle/reference/catalog/freq_2.cpp -->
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
  pluss::kindle::FreqOptions options;
  options.top = 1;
  std::cout << sales.freq(options) << "\n";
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
region                   | Series       | Series[int64]    | 1       | [2]                                              
q                        | Series       | Series[int64]    | 1       | [2]                                              
amt                      | Series       | Series[int64]    | 1       | [1]                                              
========================================================================================================================
```
<!-- /example -->

### Example 3

Missing values are left out by default.

<!-- example: kindle/reference/catalog/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"q", Stream(pluss::make_series({1.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << sales.freq() << "\n";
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
q                        | Series       | Series[int64]    | 2       | [1, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

With `dropnull` false, missing values are counted too.

<!-- example: kindle/reference/catalog/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"q", Stream(pluss::make_series({1.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << sales.freq(options) << "\n";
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
q                        | Series       | Series[int64]    | 3       | [1, 1, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/freq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.freq() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`contingency`](contingency.md): count pairs
- [`distinct`](distinct.md): the values without counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fold.html">
    <span class="label">Previous</span>
    <span class="title">fold</span>
  </a>
  <a class="next-link" href="from_json.html">
    <span class="label">Next</span>
    <span class="title">from_json</span>
  </a>
</div>

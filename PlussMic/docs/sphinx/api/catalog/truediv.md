<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1bf927feaec2 -->

# Catalog::truediv

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::truediv(double other) const
pluss::kindle::Catalog pluss::kindle::Catalog::truediv(const pluss::kindle::Catalog& other) const
pluss::kindle::Catalog pluss::kindle::Catalog::truediv(const pluss::kindle::Catalog& other, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

The quotient (the same as `div`) of every key and a number, or of every key and the matching key of another catalog. Each key is worked on its own; a key that is not numbers is an error.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A number, used with every value; or a catalog with the same keys, used entry by entry. |
| `policy` | How a ragged catalog is lined up with the other. Without one, rows line up from the head and a row the other side lacks is left out. Its fields are listed on [`Catalog::add`](add.md). |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the policy cannot be applied to the lengths given (`Exact` or `absent = Error` with unequal lengths, `Label` without labels, `Anchor`, `ForwardFill`, `BackwardFill` or `Interpolate` for a pair), and when either catalog was declared without a value. Keys that are not numbers, and keys only one side has, are kept as they are.

## Practical Examples

### Example 1

With a number, every value of every key is divided by it.

<!-- example: kindle/reference/catalog/truediv_1.cpp -->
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
  std::cout << data.truediv(2.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [1.5, 0.5, 2, 1]                                 
visits                   | Series       | Series[float64]  | 4       | [5, 10, 15, 20]                                  
========================================================================================================================
```
<!-- /example -->

### Example 2

Another catalog with the same keys works on matching entries.

<!-- example: kindle/reference/catalog/truediv_2.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.truediv(other) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 10, 10, 10]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A shorter catalog: entries that the other side lacks are left out of the result by default.

<!-- example: kindle/reference/catalog/truediv_3.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.truediv(other) << "\n";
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
visits                   | Series       | Series[float64]  | 3       | [10, 10, 10]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

A policy pads the entries the other side lacks with missing values, so the result keeps its length.

<!-- example: kindle/reference/catalog/truediv_4.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.truediv(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, NULL]                                  
visits                   | Series       | Series[float64]  | 4       | [10, 10, 10, NULL]                               
========================================================================================================================
```
<!-- /example -->

### Example 5

Or keeps only the rows both sides have.

<!-- example: kindle/reference/catalog/truediv_5.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Shortest;
  std::cout << data.truediv(other, policy) << "\n";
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
visits                   | Series       | Series[float64]  | 3       | [10, 10, 10]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

A key only one side has is kept as it is.

<!-- example: kindle/reference/catalog/truediv_6.cpp -->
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
  const auto other = Catalog({
      {"height", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.truediv(other) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, height]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
height                   | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 7

A key that is not numbers passes through unchanged.

<!-- example: kindle/reference/catalog/truediv_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho"}))},
      {"rank", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.truediv(2.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, rank]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Tema, Ho]                                
rank                     | Series       | Series[float64]  | 3       | [0.5, 1, 1.5]                                    
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: with `Exact`, catalogs of different lengths are refused.

<!-- example: kindle/reference/catalog/truediv_8.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Exact;
  try {
    std::cout << data.truediv(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "truediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
truediv: Catalog::truediv: the streams have different lengths (4 and 3)
```
<!-- /example -->

### Example 9

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/truediv_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.truediv(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "truediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
truediv: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rtruediv`](rtruediv.md): the number on the left

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transpose.html">
    <span class="label">Previous</span>
    <span class="title">transpose</span>
  </a>
  <a class="next-link" href="ts.html">
    <span class="label">Next</span>
    <span class="title">ts</span>
  </a>
</div>

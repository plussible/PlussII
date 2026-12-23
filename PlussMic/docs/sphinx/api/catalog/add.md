<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d4f2c0bb968b -->

# Catalog::add

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::add(double other) const
pluss::kindle::Catalog pluss::kindle::Catalog::add(const pluss::kindle::Catalog& other) const
pluss::kindle::Catalog pluss::kindle::Catalog::add(const pluss::kindle::Catalog& other, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

The sum of every key and a number, or of every key and the matching key of another catalog. Each key is worked on its own; a key that is not numbers is an error.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A number, used with every value; or a catalog with the same keys, used entry by entry. |
| `policy` | How a ragged catalog is lined up with the other. Without one, rows line up from the head and a row the other side lacks is left out. Its fields are listed on this page. |

### Ragged policy fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `domain` | `Policy::Domain` | `Longest` | Which rows take part. `Longest` uses the longer side; `Shortest` only the rows both have; `Exact` requires equal lengths and raises otherwise; `Anchor` is for reductions over many keys and is refused for a pair. |
| `alignment` | `Policy::Matching` | `Head` | How rows meet. `Head` lines both up from the first row; `Tail` from the last row; `Label` matches by row label and needs both sides labelled. Change it when the shorter side holds the latest rows. |
| `absent` | `Policy::Absent` | `Skip` | What a row one side lacks becomes. `Skip` leaves it out; `Null` keeps it as a missing value; `Fill` uses `fill`; `Error` raises when lengths differ. `ForwardFill`, `BackwardFill` and `Interpolate` are for reductions and are refused for a pair. |
| `fill` | `std::optional<FillValue>` | `none` | The value `Fill` writes into every absent row. Change it to pick the neutral value of the operation, such as 0 for a sum. |
| `fills` | `map of key to FillValue` | `empty` | A fill value for named keys, which takes precedence over `fill`. Change it when the keys need different neutral values. |
| `nulls, materialize, loss, min_support, anchor_stream` | `various` | `defaults` | Read by reductions and by plots. A binary operation between two catalogs ignores them, so changing them here has no effect. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the policy cannot be applied to the lengths given (`Exact` or `absent = Error` with unequal lengths, `Label` without labels, `Anchor`, `ForwardFill`, `BackwardFill` or `Interpolate` for a pair), and when either catalog was declared without a value. Keys that are not numbers, and keys only one side has, are kept as they are.

## Practical Examples

### Example 1

With a number, every value of every key is increased by it.

<!-- example: kindle/reference/catalog/add_1.cpp -->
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
  std::cout << data.add(2.0) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [5, 3, 6, 4]                                     
visits                   | Series       | Series[float64]  | 4       | [12, 22, 32, 42]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Another catalog with the same keys works on matching entries.

<!-- example: kindle/reference/catalog/add_2.cpp -->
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
  std::cout << data.add(other) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 2, 5, 3]                                     
visits                   | Series       | Series[float64]  | 4       | [11, 22, 33, 44]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A shorter catalog: entries that the other side lacks are left out of the result by default.

<!-- example: kindle/reference/catalog/add_3.cpp -->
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
  std::cout << data.add(other) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [4, 2, 5]                                        
visits                   | Series       | Series[float64]  | 3       | [11, 22, 33]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

A policy pads the entries the other side lacks with missing values, so the result keeps its length.

<!-- example: kindle/reference/catalog/add_4.cpp -->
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
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 2, 5, NULL]                                  
visits                   | Series       | Series[float64]  | 4       | [11, 22, 33, NULL]                               
========================================================================================================================
```
<!-- /example -->

### Example 5

Or keeps only the rows both sides have.

<!-- example: kindle/reference/catalog/add_5.cpp -->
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
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [4, 2, 5]                                        
visits                   | Series       | Series[float64]  | 3       | [11, 22, 33]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

A key only one side has is kept as it is.

<!-- example: kindle/reference/catalog/add_6.cpp -->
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
  std::cout << data.add(other) << "\n";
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

<!-- example: kindle/reference/catalog/add_7.cpp -->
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
  std::cout << data.add(2.0) << "\n";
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
rank                     | Series       | Series[float64]  | 3       | [3, 4, 5]                                        
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: with `Exact`, catalogs of different lengths are refused.

<!-- example: kindle/reference/catalog/add_8.cpp -->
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
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog::add: the streams have different lengths (4 and 3)
```
<!-- /example -->

### Example 9

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/add_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.add(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 10

`Tail` lines the rows up from the last row, so the shorter side meets the latest rows; with `Skip` the earlier rows are left out.

<!-- example: kindle/reference/catalog/add_10.cpp -->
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
  policy.alignment = pluss::mic::Policy::Matching::Tail;
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [2, 5, 3]                                        
visits                   | Series       | Series[float64]  | 3       | [21, 32, 43]                                     
========================================================================================================================
```
<!-- /example -->

### Example 11

`Tail` with `Null` keeps the earlier rows as missing values.

<!-- example: kindle/reference/catalog/add_11.cpp -->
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
  policy.alignment = pluss::mic::Policy::Matching::Tail;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [NULL, 2, 5, 3]                                  
visits                   | Series       | Series[float64]  | 4       | [NULL, 21, 32, 43]                               
========================================================================================================================
```
<!-- /example -->

### Example 12

`Fill` writes `fill` where a side lacks a row, so a sum with 0 keeps the longer side as it is.

<!-- example: kindle/reference/catalog/add_12.cpp -->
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
  policy.absent = pluss::mic::Policy::Absent::Fill;
  policy.fill = pluss::mic::FillValue(0.0);
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 2, 5, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [11, 22, 33, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 13

`fills` gives named keys their own fill value, and it wins over `fill`.

<!-- example: kindle/reference/catalog/add_13.cpp -->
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
  policy.absent = pluss::mic::Policy::Absent::Fill;
  policy.fill = pluss::mic::FillValue(0.0);
  policy.fills.emplace("visits", pluss::mic::FillValue(100.0));
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 2, 5, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [11, 22, 33, 140]                                
========================================================================================================================
```
<!-- /example -->

### Example 14

`Label` matches rows by label instead of position; rows without a partner are left out under `Skip`.

<!-- example: kindle/reference/catalog/add_14.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"x", Stream(pluss::make_series({1.0, 2.0, 3.0})).with_label(pluss::make_note({"a", "b", "c"}))}});
  const auto other = Catalog({{"x", Stream(pluss::make_series({10.0, 20.0})).with_label(pluss::make_note({"c", "a"}))}});
  pluss::mic::Policy::Ragged policy;
  policy.alignment = pluss::mic::Policy::Matching::Label;
  std::cout << data.add(other, policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 2       | [21, 13]                                         
========================================================================================================================
```
<!-- /example -->

### Example 15

`Label` with `Null` keeps the unmatched rows as missing values.

<!-- example: kindle/reference/catalog/add_15.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"x", Stream(pluss::make_series({1.0, 2.0, 3.0})).with_label(pluss::make_note({"a", "b", "c"}))}});
  const auto other = Catalog({{"x", Stream(pluss::make_series({10.0, 20.0})).with_label(pluss::make_note({"c", "a"}))}});
  pluss::mic::Policy::Ragged policy;
  policy.alignment = pluss::mic::Policy::Matching::Label;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.add(other, policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 3       | [21, NULL, 13]                                   
========================================================================================================================
```
<!-- /example -->

### Example 16

`Exact` accepts catalogs of equal length.

<!-- example: kindle/reference/catalog/add_16.cpp -->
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
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Exact;
  std::cout << data.add(other, policy) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [4, 2, 5, 3]                                     
visits                   | Series       | Series[float64]  | 4       | [11, 22, 33, 44]                                 
========================================================================================================================
```
<!-- /example -->

### Example 17

An error: `Exact` refuses catalogs of different lengths.

<!-- example: kindle/reference/catalog/add_17.cpp -->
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
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog::add: the streams have different lengths (4 and 3)
```
<!-- /example -->

### Example 18

An error: `absent = Error` also refuses different lengths.

<!-- example: kindle/reference/catalog/add_18.cpp -->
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
  policy.absent = pluss::mic::Policy::Absent::Error;
  try {
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog::add: the streams have different lengths (4 and 3)
```
<!-- /example -->

### Example 19

An error: `Anchor` has no named key to anchor on in a pair.

<!-- example: kindle/reference/catalog/add_19.cpp -->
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
  policy.domain = pluss::mic::Policy::Domain::Anchor;
  try {
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog::add: an anchor stream is required exactly when domain == Anchor
```
<!-- /example -->

### Example 20

An error: `ForwardFill` is for reductions, not pairs.

<!-- example: kindle/reference/catalog/add_20.cpp -->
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
  policy.absent = pluss::mic::Policy::Absent::ForwardFill;
  try {
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog::add: absent must be Skip, Null, Fill or Error for Catalog-with-Catalog
```
<!-- /example -->

### Example 21

An error: `Label` needs both sides labelled.

<!-- example: kindle/reference/catalog/add_21.cpp -->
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
  pluss::mic::Policy::Ragged policy;
  policy.alignment = pluss::mic::Policy::Matching::Label;
  try {
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Catalog::add: label alignment needs labelled streams
```
<!-- /example -->

## See Also

- [`radd`](radd.md): the number on the left

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="abs.html">
    <span class="label">Previous</span>
    <span class="title">abs</span>
  </a>
  <a class="next-link" href="aggregate.html">
    <span class="label">Next</span>
    <span class="title">aggregate</span>
  </a>
</div>

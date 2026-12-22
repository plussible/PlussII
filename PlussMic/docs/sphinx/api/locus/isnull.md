<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e7a8e2cfe970 -->

# Locus::isnull

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::isnull() const
```

## What It Does

Marks the missing values (nulls) in every table. NaN and infinity are values, not missing cells, so they are false here: [`isnan`](isnan.md) and [`isinf`](isinf.md) find those. Relationships and metadata are kept.

## Parameters

None.

## Returns

A `Locus` with the same table names, each holding true and false for every cell.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark the missing values in every table.

<!-- example: bundle/reference/locus/isnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  std::cout << data.isnull().catalog("readings") << "\n";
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
score                    | Series       | Series[bool]     | 5       | [false, false, false, ..., true]                 
visits                   | Series       | Series[bool]     | 5       | [false, false, false, ..., false]                
========================================================================================================================
```
<!-- /example -->

### Example 2

Nothing to find: every flag is false (or true for the `not` forms).

<!-- example: bundle/reference/locus/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::cout << data.isnull().catalog("orders") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [order_id, customer_id, total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
order_id                 | Series       | Series[bool]     | 4       | [false, false, false, false]                     
customer_id              | Series       | Series[bool]     | 4       | [false, false, false, false]                     
total                    | Series       | Series[bool]     | 4       | [false, false, false, false]                     
========================================================================================================================
```
<!-- /example -->

### Example 3

A stream that is text is read too: it holds no NaN or infinity, so each flag says so.

<!-- example: bundle/reference/locus/isnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}, {"score", Stream(pluss::make_series({1.0, 2.0}))}})},
  });
  std::cout << data.isnull().catalog("places") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Series       | Series[bool]     | 2       | [false, false]                                   
score                    | Series       | Series[bool]     | 2       | [false, false]                                   
========================================================================================================================
```
<!-- /example -->

### Example 4

Every table is flagged, not only the first.

<!-- example: bundle/reference/locus/isnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  std::cout << data.isnull().catalog("extra") << "\n";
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
score                    | Series       | Series[bool]     | 5       | [false, true, false, ..., false]                 
========================================================================================================================
```
<!-- /example -->

### Example 5

The table names are kept.

<!-- example: bundle/reference/locus/isnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  std::cout << data.isnull().ntables() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 6

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/isnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto taken = std::move(data);
  try {
    std::cout << data.isnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour
- [`dropnan`](dropnan.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isneginf.html">
    <span class="label">Previous</span>
    <span class="title">isneginf</span>
  </a>
  <a class="next-link" href="isposinf.html">
    <span class="label">Next</span>
    <span class="title">isposinf</span>
  </a>
</div>

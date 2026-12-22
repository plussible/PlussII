<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 14af5d30e0aa -->

# Locus::fillnull

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::fillnull(double value) const
template <std::integral T> pluss::bundle::Locus pluss::bundle::Locus::fillnull(T value) const
pluss::bundle::Locus pluss::bundle::Locus::fillnull(const pluss::mic::FillValue& value) const
pluss::bundle::Locus pluss::bundle::Locus::fillnull(std::string_view value) const
pluss::bundle::Locus pluss::bundle::Locus::fillnull(const char* value) const
pluss::bundle::Locus pluss::bundle::Locus::fillnull(const pluss::Timeline& value) const
pluss::bundle::Locus pluss::bundle::Locus::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value in every table with a value, in each stream that can hold it: a number goes into numeric streams, text into text streams, a timeline value into time streams and a duration into duration streams. NaN and infinity are values, not missing cells; use [`fillnan`](fillnan.md) and [`fillinf`](fillinf.md) for those. Relationships and metadata are kept.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The replacement: a `double`, any integer, a `pluss::mic::FillValue`, text (`std::string_view` or a string literal), a `pluss::Timeline` or a `pluss::Duration`. |

## Returns

A `Locus` with the same table names and the missing cells filled.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A number (`double`) fills the numeric streams.

<!-- example: bundle/reference/locus/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(0.5).catalog("readings") << "\n";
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
score                    | Series       | Series[float64]  | 5       | [0.5, 9, 4, ..., 5]                              
========================================================================================================================
```
<!-- /example -->

### Example 2

A whole number fills them too.

<!-- example: bundle/reference/locus/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(0).catalog("readings") << "\n";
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
score                    | Series       | Series[float64]  | 5       | [0, 9, 4, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 3

A `pluss::mic::FillValue` holding a number.

<!-- example: bundle/reference/locus/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).catalog("readings") << "\n";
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
score                    | Series       | Series[float64]  | 5       | [-1, 9, 4, ..., 5]                               
========================================================================================================================
```
<!-- /example -->

### Example 4

Text (`std::string_view`) fills the text streams and leaves the numbers as they are.

<!-- example: bundle/reference/locus/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(std::string_view("unknown")).catalog("places") << "\n";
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
city                     | Note         | Note             | 3       | [Accra, unknown, Ho]                             
score                    | Series       | Series[float64]  | 3       | [3, NULL, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

A string literal reads as text.

<!-- example: bundle/reference/locus/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull("unknown").catalog("places") << "\n";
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
city                     | Note         | Note             | 3       | [Accra, unknown, Ho]                             
score                    | Series       | Series[float64]  | 3       | [3, NULL, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

A `pluss::Timeline` fills the time streams.

<!-- example: bundle/reference/locus/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"events", Catalog({{"when", Stream(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})).catalog("events") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [when]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
when                     | Timeline     | Timeline         | 3       | [2025-01-01T00:00:00.000~, 2000-01-01T00:00:00.0~
========================================================================================================================
```
<!-- /example -->

### Example 7

A `pluss::Duration` fills the duration streams.

<!-- example: bundle/reference/locus/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"jobs", Catalog({{"took", Stream(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).catalog("jobs") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [took]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
took                     | Duration     | duration64[ns]   | 3       | [PT30S, PT1M, PT1M30S]                           
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/fillnull_8.cpp -->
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
    std::cout << data.fillnull(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>

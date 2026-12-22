<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1a32336405c6 -->

# Nexus::fillnull

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(double value) const
template <std::integral T> pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(T value) const
pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(const pluss::mic::FillValue& value) const
pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(std::string_view value) const
pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(const char* value) const
pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(const pluss::Timeline& value) const
pluss::bundle::Nexus pluss::bundle::Nexus::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value in every table with a value, in each feature that can hold it: a number goes into numeric features, text into text features, a timeline value into time features and a duration into duration features. NaN and infinity are values, not missing cells; use [`fillnan`](fillnan.md) and [`fillinf`](fillinf.md) for those. Relationships and metadata are kept.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The replacement: a `double`, any integer, a `pluss::mic::FillValue`, text (`std::string_view` or a string literal), a `pluss::Timeline` or a `pluss::Duration`. |

## Returns

A `Nexus` with the same table names and the missing cells filled.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A number (`double`) fills the numeric features.

<!-- example: bundle/reference/nexus/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(0.5).frame("readings") << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | 0.5  
1    | 9    
2    | 4    
3    | 0.5  
4    | 5    
------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 2

A whole number fills them too.

<!-- example: bundle/reference/nexus/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(0).frame("readings") << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | 0    
1    | 9    
2    | 4    
3    | 0    
4    | 5    
------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 3

A `pluss::mic::FillValue` holding a number.

<!-- example: bundle/reference/nexus/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).frame("readings") << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | -1   
1    |  9   
2    |  4   
3    | -1   
4    |  5   
------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 4

Text (`std::string_view`) fills the text features and leaves the numbers as they are.

<!-- example: bundle/reference/nexus/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(std::string_view("unknown")).frame("places") << "\n";
  return 0;
}
```

Output

```text
=====================
     | city     score
---------------------
0    | Accra    3    
1    | unknown  NULL 
2    | Ho       4    
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

A string literal reads as text.

<!-- example: bundle/reference/nexus/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull("unknown").frame("places") << "\n";
  return 0;
}
```

Output

```text
=====================
     | city     score
---------------------
0    | Accra    3    
1    | unknown  NULL 
2    | Ho       4    
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

A `pluss::Timeline` fills the time features.

<!-- example: bundle/reference/nexus/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"events", DataFrame({{"when", Shelf(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})).frame("events") << "\n";
  return 0;
}
```

Output

```text
=================
     | when      
-----------------
0    | 2025-01-01
1    | 2000-01-01
2    | 2025-03-01
-----------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 7

A `pluss::Duration` fills the duration features.

<!-- example: bundle/reference/nexus/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"jobs", DataFrame({{"took", Shelf(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).frame("jobs") << "\n";
  return 0;
}
```

Output

```text
==============
     | took   
--------------
0    | PT30S  
1    | PT1M   
2    | PT1M30S
--------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 8

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/fillnull_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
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
fillnull: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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

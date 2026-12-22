<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 57ba909bab30 -->

# Atlas::fillnull

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::fillnull(double value) const
template <std::integral T> pluss::table::Atlas pluss::table::Atlas::fillnull(T value) const
pluss::table::Atlas pluss::table::Atlas::fillnull(const pluss::mic::FillValue& value) const
pluss::table::Atlas pluss::table::Atlas::fillnull(std::string_view value) const
pluss::table::Atlas pluss::table::Atlas::fillnull(const char* value) const
pluss::table::Atlas pluss::table::Atlas::fillnull(const pluss::Timeline& value) const
pluss::table::Atlas pluss::table::Atlas::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value with a value, in each feature that can hold it: a number goes into numeric features, text into text features, a timeline value into time features and a duration into duration features. NaN and infinity are values, not missing cells, and are left alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing shelf: a number (`double` or any integer), `std::string_view` or a string literal, `pluss::Timeline`, `pluss::Duration`, or a `pluss::mic::FillValue` holding one of them. A feature of another type is left as it is. |

## Returns

An `Atlas` of the same depth and features with the gaps filled.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- `double`
- integer
- `FillValue`
- `std::string_view`
- string literal
- `pluss::Timeline`
- `pluss::Duration`
- undefined atlas

### Example 1

A number (`double`) fills the numeric features.

<!-- example: table/reference/atlas/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({1.0, 9.0, 9.0, 4.0, 2.0}), pluss::make_series({true, false, false, true, true}))}}),
  });
  std::cout << data.fillnull(0.5).frame(0) << "\n";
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

<!-- example: table/reference/atlas/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({1.0, 9.0, 9.0, 4.0, 2.0}), pluss::make_series({true, false, false, true, true}))}}),
  });
  std::cout << data.fillnull(0).frame(0) << "\n";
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

<!-- example: table/reference/atlas/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({1.0, 9.0, 9.0, 4.0, 2.0}), pluss::make_series({true, false, false, true, true}))}}),
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).frame(0) << "\n";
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

<!-- example: table/reference/atlas/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(std::string_view("unknown")).frame(0) << "\n";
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

<!-- example: table/reference/atlas/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull("unknown").frame(0) << "\n";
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

<!-- example: table/reference/atlas/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})).frame(0) << "\n";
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

<!-- example: table/reference/atlas/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"took", Shelf(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).frame(0) << "\n";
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

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/fillnull_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.fillnull(0.0).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropnull`](dropnull.md): remove the cases with gaps
- [`isnull`](isnull.md): mark the gaps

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

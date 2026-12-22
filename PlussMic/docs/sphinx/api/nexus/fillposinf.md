<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fcc777954ca2 -->

# Nexus::fillposinf

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::fillposinf(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces positive infinity in every table with a number.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The replacement, a `pluss::mic::FillValue` holding a number. |

## Returns

A `Nexus` with the same table names and the values replaced.

## Errors

Raises `pluss::Error` when the replacement is not a number, and when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Replace positive infinity with a number.

<!-- example: bundle/reference/nexus/fillposinf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  std::cout << data.fillposinf(pluss::mic::FillValue(0.0)).frame("readings") << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | -inf   10    
1    |  NaN   20    
2    |  0     30    
3    |  3     40    
4    | NULL   50    
--------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 2

The replacement can be negative or fractional.

<!-- example: bundle/reference/nexus/fillposinf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  std::cout << data.fillposinf(pluss::mic::FillValue(-1.5)).frame("readings") << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | -inf   10    
1    |  NaN   20    
2    | -1.5   30    
3    |  3     40    
4    | NULL   50    
--------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 3

Every table is filled, not only the first.

<!-- example: bundle/reference/nexus/fillposinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  std::cout << data.fillposinf(pluss::mic::FillValue(0.0)).frame("extra") << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | 1    
1    | NULL 
2    | NaN  
3    | 4    
4    | 5    
------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 4

A feature that is text is left as it is.

<!-- example: bundle/reference/nexus/fillposinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema"}))}, {"score", Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  std::cout << data.fillposinf(pluss::mic::FillValue(0.0)).frame("places") << "\n";
  return 0;
}
```

Output

```text
===================
     | city   score
-------------------
0    | Accra  1    
1    | Tema   2    
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: the replacement must be a number.

<!-- example: bundle/reference/nexus/fillposinf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}})},
      {"extra", DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}})},
  });
  try {
    std::cout << data.fillposinf(pluss::mic::FillValue("n/a")) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillposinf: Nexus::fillposinf: this fill needs a number, not text
```
<!-- /example -->

### Example 6

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/fillposinf_6.cpp -->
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
    std::cout << data.fillposinf(pluss::mic::FillValue(0.0)) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillposinf: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="fingerprint.html">
    <span class="label">Next</span>
    <span class="title">fingerprint</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b12c418a063d -->

# Nexus::isnull

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::isnull() const
```

## What It Does

Marks the missing values (nulls) in every table. NaN and infinity are values, not missing cells, so they are false here: [`isnan`](isnan.md) and [`isinf`](isinf.md) find those. Relationships and metadata are kept.

## Parameters

None.

## Returns

A `Nexus` with the same table names, each holding true and false for every cell.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark the missing values in every table.

<!-- example: bundle/reference/nexus/isnull_1.cpp -->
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
  std::cout << data.isnull().frame("readings") << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | false  false 
1    | false  false 
2    | false  false 
3    | false  false 
4    | true   false 
--------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 2

Nothing to find: every flag is false (or true for the `not` forms).

<!-- example: bundle/reference/nexus/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::cout << data.isnull().frame("orders") << "\n";
  return 0;
}
```

Output

```text
===================================
     | order_id  customer_id  total
-----------------------------------
0    | false     false        false
1    | false     false        false
2    | false     false        false
3    | false     false        false
-----------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

A feature that is text is read too: it holds no NaN or infinity, so each flag says so.

<!-- example: bundle/reference/nexus/isnull_3.cpp -->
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
  std::cout << data.isnull().frame("places") << "\n";
  return 0;
}
```

Output

```text
===================
     | city   score
-------------------
0    | false  false
1    | false  false
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 4

Every table is flagged, not only the first.

<!-- example: bundle/reference/nexus/isnull_4.cpp -->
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
  std::cout << data.isnull().frame("extra") << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | false
1    | true 
2    | false
3    | false
4    | false
------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 5

The table names are kept.

<!-- example: bundle/reference/nexus/isnull_5.cpp -->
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
  std::cout << data.isnull().size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 6

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/isnull_6.cpp -->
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
    std::cout << data.isnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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

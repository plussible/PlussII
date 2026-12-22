<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 878facf0ce27 -->

# Nexus::notnan

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::notnan() const
```

## What It Does

Marks the values that are not NaN: the opposite of [`isnan`](isnan.md). A missing cell and an infinity are true here.

## Parameters

None.

## Returns

A `Nexus` with the same table names, each holding true and false for every cell.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark the values that are not NaN in every table.

<!-- example: bundle/reference/nexus/notnan_1.cpp -->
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
  std::cout << data.notnan().frame("readings") << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | true   true  
1    | false  true  
2    | true   true  
3    | true   true  
4    | true   true  
--------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 2

Nothing to find: every flag is false (or true for the `not` forms).

<!-- example: bundle/reference/nexus/notnan_2.cpp -->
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
  std::cout << data.notnan().frame("orders") << "\n";
  return 0;
}
```

Output

```text
===================================
     | order_id  customer_id  total
-----------------------------------
0    | true      true         true 
1    | true      true         true 
2    | true      true         true 
3    | true      true         true 
-----------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

A feature that is text is read too: it holds no NaN or infinity, so each flag says so.

<!-- example: bundle/reference/nexus/notnan_3.cpp -->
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
  std::cout << data.notnan().frame("places") << "\n";
  return 0;
}
```

Output

```text
==================
     | city  score
------------------
0    | true  true 
1    | true  true 
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 4

Every table is flagged, not only the first.

<!-- example: bundle/reference/nexus/notnan_4.cpp -->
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
  std::cout << data.notnan().frame("extra") << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | true 
1    | true 
2    | false
3    | true 
4    | true 
------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 5

The table names are kept.

<!-- example: bundle/reference/nexus/notnan_5.cpp -->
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
  std::cout << data.notnan().size() << "\n";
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

<!-- example: bundle/reference/nexus/notnan_6.cpp -->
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
    std::cout << data.notnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnan: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notinf.html">
    <span class="label">Previous</span>
    <span class="title">notinf</span>
  </a>
  <a class="next-link" href="notnull.html">
    <span class="label">Next</span>
    <span class="title">notnull</span>
  </a>
</div>

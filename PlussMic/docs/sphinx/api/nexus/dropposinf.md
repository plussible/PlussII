<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1ca369f30e55 -->

# Nexus::dropposinf

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::dropposinf() const
```

## What It Does

Removes, from every table, the cases where any feature holds positive infinity.

## Parameters

None.

## Returns

A `Nexus` with the same table names; each table is shortened on its own.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Remove the cases that hold positive infinity, in each table separately.

<!-- example: bundle/reference/nexus/dropposinf_1.cpp -->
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
  std::cout << data.dropposinf().frame("readings") << "\n";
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
3    |  3     40    
4    | NULL   50    
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

A table with nothing to remove is returned as it was.

<!-- example: bundle/reference/nexus/dropposinf_2.cpp -->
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
  std::cout << data.dropposinf().frame("orders") << "\n";
  return 0;
}
```

Output

```text
===================================
     | order_id  customer_id  total
-----------------------------------
0    | 10        1            25   
1    | 11        1            40   
2    | 12        2            15   
3    | 13        2            30   
-----------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

Every table is shortened, not only the first.

<!-- example: bundle/reference/nexus/dropposinf_3.cpp -->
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
  std::cout << data.dropposinf().frame("extra") << "\n";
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

A feature that is text never causes a drop.

<!-- example: bundle/reference/nexus/dropposinf_4.cpp -->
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
  std::cout << data.dropposinf().frame("places") << "\n";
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

The table names are kept.

<!-- example: bundle/reference/nexus/dropposinf_5.cpp -->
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
  std::cout << data.dropposinf().size() << "\n";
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

<!-- example: bundle/reference/nexus/dropposinf_6.cpp -->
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
    std::cout << data.dropposinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropposinf: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropnull.html">
    <span class="label">Previous</span>
    <span class="title">dropnull</span>
  </a>
  <a class="next-link" href="duplicates.html">
    <span class="label">Next</span>
    <span class="title">duplicates</span>
  </a>
</div>

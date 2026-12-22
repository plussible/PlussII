<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 68ae7e26cbbf -->

# Atlas::isnull

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::isnull() const
```

## What It Does

Marks the missing values (nulls). NaN and infinity are values, not missing cells, so they are false here: [`isnan`](isnan.md) and [`isinf`](isinf.md) find those.

## Parameters

None.

## Returns

An `Atlas` of the same depth and features holding true and false for every case.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Mark the missing values in two dates.

<!-- example: table/reference/atlas/isnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Shelf(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  std::cout << data.isnull().frame(0) << "\n";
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

<!-- example: table/reference/atlas/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.isnull().frame(0) << "\n";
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
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

A feature that is text is read too: it holds no NaN or infinity, so each flag says so.

<!-- example: table/reference/atlas/isnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema"}))}, {"score", Shelf(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.isnull().frame(0) << "\n";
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

Look at the flags of the second date.

<!-- example: table/reference/atlas/isnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Shelf(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  std::cout << data.isnull().frame(1) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | false  false 
1    | true   false 
2    | false  false 
3    | false  false 
4    | false  false 
--------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/isnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.isnull().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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

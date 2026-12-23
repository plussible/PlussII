<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e125f56eaaff -->

# Shelf::round

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::round(std::int64_t decimals = 0) const
```

## What It Does

Rounds every element to `decimals` decimal places (`0` means the nearest whole
number). Requires the shelf to be `Series`-kind. For `decimals != 0`, the
implementation scales up by `10^decimals`, rounds to the nearest whole number, then
scales back down — the same multiply/round/divide approach most numeric libraries
use for decimal rounding.

- Requires the calling shelf to be `Series`-kind.
- `decimals != 0` is implemented as scale-up, round, scale-down — subject to the
  same floating-point representation limits as any multiply/divide-based rounding.
- A `NULL` cell on input stays `NULL` on output.

## Parameters

**decimals** (`std::int64_t`, default `0`)

Number of decimal places to round to. `0` rounds to the nearest integer value
(still returned as a floating-point `Shelf`).

## Returns

`Shelf`
    A new `Series`-kind shelf, same length as `*this`, holding the rounded values.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Round to the nearest whole number (the default).

<!-- example: table/reference/shelf/round_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({2.4, 2.6, -2.4, -2.6}));
  auto out = values.round();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2
1  3
2  -2
3  -3
ptype: Series
```
<!-- /example -->

### Example 2

Round to a specific number of decimal places.

<!-- example: table/reference/shelf/round_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto pi_ish = Shelf(pluss::make_series({3.14159, 2.71828, -1.23456}));
  auto out2 = pi_ish.round(2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  3.14
1  2.72
2  -1.23
ptype: Series
```
<!-- /example -->

### Example 3

A non-`Series` shelf throws.

<!-- example: table/reference/shelf/round_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.round();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::round is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/round_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.round();
    std::cout << "round: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::round is only valid for Series payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/round_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto pi_ish = Shelf(pluss::make_series({3.14159, 2.71828, -1.23456}));
  Shelf bad;
  try {
    auto out2 = bad.round(2);
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::abs`](abs.md) / [`Shelf::clip`](clip.md): other elementwise numeric
  transforms in the same family.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ror.html">
    <span class="label">Previous</span>
    <span class="title">ror</span>
  </a>
  <a class="next-link" href="rpow.html">
    <span class="label">Next</span>
    <span class="title">rpow</span>
  </a>
</div>

